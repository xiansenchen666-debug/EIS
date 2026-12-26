#include "data_center.h"
#include <string.h>
#include <math.h>
#include <limits.h>
#include "main.h"
#include "ProjectConfig.h"
#include "MSP_INIT_LIST.h"
#include "SSP_DR19_CONFIG.h"
#include "BSP_BQ7982X.h"
#include "ntc_lookup.h"

/*
 * BQ 数据进入保护链的统一入口
 * ============================
 * BQ 监控/SSP_EIS 先把电压、电流和故障写到 gDataCenter，再调用本文件
 * 的提交函数记录 valid 标志和采样时间。保护层不直接信任数组中的数值，
 * 而是同时检查“值有效”和“未过期”。通信失败、睡眠或超时会撤销 valid，
 * 即使旧数值仍留在 RAM 中也不能继续控制 MOS。
 */

#ifdef MSP_USED_MODULE_ADC
#include "MSP_ADC.h"
#include "MSP_GPIO.h"
#endif

tDataCenter_t gDataCenter = {0};

// BQ 各类采样分别维护有效位和时间戳，互不代替。
static bool sCellSampleValid;
static uint32_t sCellSampleTick;
static uint8_t sCellSampleCount;
static bool sBqFaultSampleValid;
static uint32_t sBqFaultSampleTick;
static bool sNtc1Valid;
static bool sNtc2Valid;
static bool sBqCurrentValid;
static bool sBqCellTempValid;
static uint32_t sNtc1SampleTick;
static uint32_t sNtc2SampleTick;
static uint32_t sBqCurrentSampleTick;
static uint32_t sBqCellTempSampleTick;
static int16_t sBqCellTempDeciC;
static int32_t sBqCurrentProtectionMa;
static int32_t sBqCurrentDisplayMa;
static bool sBqCurrentDisplayFilterInitialized;
static bool sPb1CurrentValid;
static uint32_t sPb1CurrentSampleTick;
static uint16_t sPb1CurrentRaw;
static int32_t sPb1CurrentVoltageUv;
static int32_t sPb1CurrentMa;

static bool DataCenter_IsFresh(bool valid, uint32_t sample_tick, uint32_t max_age_ms)
{
    // 无符号 tick 差支持计数器自然回绕；有效且年龄未超限才算新鲜。
    return valid && ((uint32_t)(sys_gettick() - sample_tick) <= max_age_ms);
}

bool DataCenter_MarkCellSampleValid(uint8_t cell_count)
{
    /* 调用者必须先写完全部 cell_volt[] 再提交。任一有效通道为 0 都拒绝
     * 整组样本，防止半帧或未初始化数组参与过压/欠压判断。 */
    uint8_t i;
    bool valid = (cell_count > 0u) &&
                 (cell_count <= DR19_CELL_COUNT) &&
                 (cell_count <= DC_MAX_CELL_NUM);

    for (i = 0u; valid && (i < cell_count); i++)
    {
        if (gDataCenter.Sample.cell_volt[i] == 0u)
        {
            valid = false;
        }
    }

    sCellSampleValid = valid;
    sCellSampleCount = valid ? cell_count : 0u;
    if (valid)
    {
        sCellSampleTick = sys_gettick();
    }
    return valid;
}

void DataCenter_InvalidateCellSample(void)
{
    // 只撤销有效性；保护逻辑不会再读取残留的旧电压。
    sCellSampleValid = false;
    sCellSampleCount = 0u;
}

bool DataCenter_IsCellSampleValid(void)
{
    uint8_t i;

    if (!sCellSampleValid || (sCellSampleCount == 0u) ||
        (sCellSampleCount > DR19_CELL_COUNT) ||
        (sCellSampleCount > DC_MAX_CELL_NUM))
    {
        return false;
    }

    for (i = 0u; i < sCellSampleCount; i++)
    {
        if (gDataCenter.Sample.cell_volt[i] == 0u)
        {
            return false;
        }
    }
    return true;
}

bool DataCenter_IsCellSampleFresh(void)
{
    // 电压既要内容有效，也必须在产品配置的最大采样间隔内更新。
    return DataCenter_IsFresh(DataCenter_IsCellSampleValid(),
                              sCellSampleTick,
                              DR19_CELL_SAMPLE_MAX_AGE_MS);
}

void DataCenter_UpdateBqFaultSample(uint32_t fault_flags)
{
    // BQ 故障字与电压/电流独立提交，避免某一种采样掩盖另一种过期。
    gDataCenter.FeatDiag.flt = fault_flags;
    sBqFaultSampleTick = sys_gettick();
    sBqFaultSampleValid = true;
}

void DataCenter_InvalidateBqFaultSample(void)
{
    sBqFaultSampleValid = false;
}

bool DataCenter_IsBqFaultSampleFresh(void)
{
    return DataCenter_IsFresh(sBqFaultSampleValid,
                              sBqFaultSampleTick,
                              DR19_BQ_FAULT_SAMPLE_MAX_AGE_MS);
}

bool DataCenter_IsCurrentSampleFreshValid(void)
{
    // 保护层使用该接口确认 CURRENT1 既未饱和也未过期。
    return DataCenter_IsFresh(sBqCurrentValid,
                              sBqCurrentSampleTick,
                              DR19_BQ_CURRENT_SAMPLE_MAX_AGE_MS);
}

bool DataCenter_UpdateBqCurrentSample(uint32_t raw24, float cs_voltage_mv)
{
    /* CURRENT1 原始值是 24 位补码。先检查是否贴近 ADC 正负满量程，
     * 再用 I(mA)=Vcs(mV)/Rshunt(Ω) 换算系统电流。 */
    uint32_t raw = raw24 & 0x00FFFFFFu;
    int32_t signed_raw = ((raw & 0x00800000u) != 0u) ?
                         (int32_t)(raw | 0xFF000000u) : (int32_t)raw;
    float current_ma;
    int32_t raw_current_ma;
    int64_t display_delta;

    if (!isfinite(cs_voltage_mv) ||
        (signed_raw <= (-8388608 + DR19_BQ_CURRENT_RAIL_GUARD_COUNTS)) ||
        (signed_raw >= (8388607 - DR19_BQ_CURRENT_RAIL_GUARD_COUNTS)))
    {
        DataCenter_InvalidateBqCurrentSample();
        return false;
    }

    // 单位关系：mV / Ω = mA；当前 Rshunt 固定为 0.002 Ω。
    current_ma = cs_voltage_mv / BQ7982X_CURRENT_SHUNT_OHM;
    if (!isfinite(current_ma) ||
        (current_ma > (float)INT32_MAX) ||
        (current_ma < (float)INT32_MIN))
    {
        DataCenter_InvalidateBqCurrentSample();
        return false;
    }

    raw_current_ma = (int32_t)lroundf(current_ma);
    /* 快速通道不经过 MCU IIR，供过流保护和充放电方向判断使用。 */
    sBqCurrentProtectionMa = raw_current_ma;

    /* 显示通道始终进行同一套对称 IIR，不再让超过 100 mA 的波动绕过滤波。
     * 正负电流使用完全相同的系数，避免放电纹波被直接透传到上位机。 */
    if (!sBqCurrentDisplayFilterInitialized)
    {
        sBqCurrentDisplayMa = raw_current_ma;
        sBqCurrentDisplayFilterInitialized = true;
    }
    else
    {
        display_delta = (int64_t)raw_current_ma -
                        (int64_t)sBqCurrentDisplayMa;
        if (display_delta >= 0)
        {
            sBqCurrentDisplayMa +=
                (int32_t)((display_delta +
                           (1LL <<
                            (DR19_BQ_CURRENT_DISPLAY_FILTER_SHIFT - 1u))) >>
                          DR19_BQ_CURRENT_DISPLAY_FILTER_SHIFT);
        }
        else
        {
            sBqCurrentDisplayMa -=
                (int32_t)(((-display_delta) +
                           (1LL <<
                            (DR19_BQ_CURRENT_DISPLAY_FILTER_SHIFT - 1u))) >>
                          DR19_BQ_CURRENT_DISPLAY_FILTER_SHIFT);
        }
    }

    gDataCenter.Sample.current = sBqCurrentDisplayMa;
    sBqCurrentSampleTick = sys_gettick();
    sBqCurrentValid = true;
    return true;
}

int32_t DataCenter_GetBqCurrentMa(void)
{
    return sBqCurrentValid ? sBqCurrentDisplayMa : 0;
}

int32_t DataCenter_GetBqProtectionCurrentMa(void)
{
    return sBqCurrentValid ? sBqCurrentProtectionMa : 0;
}

void DataCenter_InvalidateBqCurrentSample(void)
{
    // 失效时电流清零，但“清零”不代表有效的零电流，必须同时检查 valid。
    sBqCurrentValid = false;
    sBqCurrentProtectionMa = 0;
    sBqCurrentDisplayMa = 0;
    sBqCurrentDisplayFilterInitialized = false;
    gDataCenter.Sample.current = 0;
}

bool DataCenter_UpdateBqCellTempSample(int16_t temperature_deci_c)
{
    /* GPIO19 使用电芯 NTC 手册的 -40..125 C 查表范围。超出范围表示
     * 开路、短路、比例值无效或换算失败，不能把端点温度用于保护。 */
    if ((temperature_deci_c < -400) || (temperature_deci_c > 1250))
    {
        DataCenter_InvalidateBqCellTempSample();
        return false;
    }

    sBqCellTempDeciC = temperature_deci_c;
    sBqCellTempSampleTick = sys_gettick();
    sBqCellTempValid = true;
    return true;
}

void DataCenter_InvalidateBqCellTempSample(void)
{
    sBqCellTempValid = false;
    sBqCellTempDeciC = 0;
}

bool DataCenter_IsBqCellTempSampleFreshValid(void)
{
    return DataCenter_IsFresh(sBqCellTempValid,
                              sBqCellTempSampleTick,
                              DR19_BQ_TEMP_SAMPLE_MAX_AGE_MS);
}

int16_t DataCenter_GetBqCellTempDeciC(void)
{
    return sBqCellTempValid ? sBqCellTempDeciC : 0;
}

int32_t DataCenter_GetBqCellTempC(void)
{
    /* 与本地 NTC 的整数温度上报保持一致：按 0.1 C 四舍五入。 */
    if (!sBqCellTempValid)
    {
        return 0;
    }
    if (sBqCellTempDeciC >= 0)
    {
        return ((int32_t)sBqCellTempDeciC + 5) / 10;
    }
    return ((int32_t)sBqCellTempDeciC - 5) / 10;
}

bool DataCenter_IsNtc1SampleFreshValid(void)
{
    return DataCenter_IsFresh(sNtc1Valid, sNtc1SampleTick, DR19_LOCAL_ADC_SAMPLE_MAX_AGE_MS);
}

uint8_t DataCenter_GetFreshNtcMask(void)
{
    uint8_t mask = 0u;
    if (DataCenter_IsNtc1SampleFreshValid())
        mask |= 1u;
    if (DataCenter_IsFresh(sNtc2Valid, sNtc2SampleTick, DR19_LOCAL_ADC_SAMPLE_MAX_AGE_MS))
        mask |= 2u;
    return mask;
}

bool DataCenter_IsPb1CurrentSampleFreshValid(void)
{
    return DataCenter_IsFresh(sPb1CurrentValid,
                              sPb1CurrentSampleTick,
                              DR19_LOCAL_ADC_SAMPLE_MAX_AGE_MS);
}

uint16_t DataCenter_GetPb1CurrentRaw(void)
{
    return sPb1CurrentRaw;
}

int32_t DataCenter_GetPb1CurrentVoltageUv(void)
{
    return sPb1CurrentVoltageUv;
}

int32_t DataCenter_GetPb1CurrentMa(void)
{
    return sPb1CurrentMa;
}

uint16_t DataCenter_GetSafetyFaultFlags(void)
{
    /* 汇总安全数据源状态：电芯、NTC1、BQ 电流、AFE 温度和 BQ 故障寄存器。
     * 无效、过期、饱和或 BQ 主动故障均产生独立 bit。 */
    uint16_t flags = 0u;
    bool ntc1_fresh;
    bool current_fresh;
    bool bq_temp_fresh;

    if (!DataCenter_IsCellSampleValid())
    {
        flags |= DC_SAFETY_FAULT_CELL_INVALID;
    }
    else if (!DataCenter_IsCellSampleFresh())
    {
        flags |= DC_SAFETY_FAULT_CELL_STALE;
    }

    ntc1_fresh = DataCenter_IsNtc1SampleFreshValid();
    current_fresh = DataCenter_IsCurrentSampleFreshValid();
    bq_temp_fresh = DataCenter_IsBqCellTempSampleFreshValid();

    if (!sNtc1Valid)
    {
        flags |= DC_SAFETY_FAULT_NTC1_RAIL;
    }
    if (!sBqCurrentValid)
    {
        flags |= DC_SAFETY_FAULT_BQ_CURRENT_INVALID;
    }
    if (!ntc1_fresh)
    {
        flags |= DC_SAFETY_FAULT_LOCAL_ADC_STALE;
    }
    if (sBqCurrentValid && !current_fresh)
    {
        flags |= DC_SAFETY_FAULT_BQ_CURRENT_STALE;
    }
    if (!sBqCellTempValid)
    {
        flags |= DC_SAFETY_FAULT_BQ_TEMP_INVALID;
    }
    else if (!bq_temp_fresh)
    {
        flags |= DC_SAFETY_FAULT_BQ_TEMP_STALE;
    }

    if (!sBqFaultSampleValid)
    {
        flags |= DC_SAFETY_FAULT_BQ_FAULT_INVALID;
    }
    else if (!DataCenter_IsBqFaultSampleFresh())
    {
        flags |= DC_SAFETY_FAULT_BQ_FAULT_STALE;
    }
    else if (gDataCenter.FeatDiag.flt != 0u)
    {
        flags |= DC_SAFETY_FAULT_BQ_FAULT_ACTIVE;
    }

    return flags;
}

bool DataCenter_AreSafetyInputsValid(void)
{
    // 完整安全输入检查，供均衡等业务使用。
    return (DataCenter_GetSafetyFaultFlags() == 0u);
}

bool DataCenter_AreMosSafetyInputsValid(void)
{
    return DataCenter_AreSafetyInputsValid();
}

/*******************************************************************************************************************
 * @brief       DataCenter_SyncVersion
 * @attention   同步固件版本区静态信息.
 *******************************************************************************************************************/
static void DataCenter_SyncVersion(void)
{
    memcpy(gDataCenter.Version.sw_ver,     (const void *)&gAppInfo.inner_version[6], 4);
    memcpy(gDataCenter.Version.hw_ver,     (const void *)&gAppInfo.inner_version[1], 4);
    memcpy(gDataCenter.Version.int_ver,    (const void *)gAppInfo.inner_version,     sizeof(gAppInfo.inner_version));
    memcpy(gDataCenter.Version.prod_model, (const void *)gAppInfo.productmodel,      sizeof(gAppInfo.productmodel));
}

#ifdef MSP_USED_MODULE_ADC
static bool DataCenter_NtcAdcToResistanceOhm(
    uint16_t adc,
    uint32_t *resistance_ohm)
{
    uint32_t denominator;

    if ((resistance_ohm == NULL) || (adc == 0u) ||
        (adc >= DR19_ADC_FULL_SCALE))
    {
        return false;
    }

    /* The fixed 10 kOhm resistor is connected to the ADC reference supply and
     * the NTC is connected to ground.  Since ADC reference and divider supply
     * are the same rail, resistance can be calculated directly from ADC ratio.
     */
    denominator = DR19_ADC_FULL_SCALE - adc;
    *resistance_ohm = (uint32_t)(
        (((uint64_t)DR19_NTC_PULLUP_OHM * adc) + (denominator / 2u)) /
        denominator);
    return true;
}

static int8_t DataCenter_RoundDeciCToC(int16_t temperature_deci_c)
{
    if (temperature_deci_c >= 0)
    {
        return (int8_t)((temperature_deci_c + 5) / 10);
    }
    return (int8_t)((temperature_deci_c - 5) / 10);
}

static void DataCenter_SyncDR19Adc(void)
{
    uint16_t ntc1_adc = 0u;
    uint16_t ntc2_adc = 0u;
    uint16_t pb1_adc = 0u;
    uint16_t pb1_sample = 0u;
    uint32_t pb1_sum = 0u;
    uint32_t ntc1_resistance_ohm = 0u;
    uint32_t ntc2_resistance_ohm = 0u;
    int32_t pb1_delta_uv;
    int16_t ntc1_temperature_deci_c = 0;
    int16_t ntc2_temperature_deci_c = 0;
    uint32_t sample_tick;
    uint8_t sample_index;
    bool ntc1_sampled;
    bool ntc2_sampled;
    bool pb1_sampled = true;

    /* Power the NTC dividers only for a complete, explicit sample window.
     * Wait a full settling interval independent of the SysTick phase;
     * NTC_EN1 is returned low immediately after both temperature channels.
     */
    MSP_GPIO_Write(eMSP_GPIO_NTC_EN1, 1u);
    delayus(DR19_NTC_SETTLE_US);
    ntc1_sampled = MSP_ADC_SampleNow(eMSP_ADC_NTC1_DR19, &ntc1_adc);
    ntc2_sampled = MSP_ADC_SampleNow(eMSP_ADC_NTC2_DR19, &ntc2_adc);
    MSP_GPIO_Write(eMSP_GPIO_NTC_EN1, 0u);

    /* PB1 is the always-on I_S output, so sample it after the switched NTC
     * window.  Averaging eight immediate conversions reduces ADC noise
     * without changing the 50 ms publication period. */
    for (sample_index = 0u;
         sample_index < DR19_PB1_CURRENT_SAMPLE_COUNT;
         sample_index++)
    {
        if (!MSP_ADC_SampleNow(eMSP_ADC_CURRENT_PB1_DR19, &pb1_sample))
        {
            pb1_sampled = false;
            break;
        }
        pb1_sum += pb1_sample;
    }
    if (pb1_sampled)
    {
        pb1_adc = (uint16_t)(
            (pb1_sum + (DR19_PB1_CURRENT_SAMPLE_COUNT / 2u)) /
            DR19_PB1_CURRENT_SAMPLE_COUNT);
    }

    sNtc1Valid = ntc1_sampled &&
                  (ntc1_adc > DR19_ADC_RAIL_GUARD_COUNTS) &&
                  (ntc1_adc < (DR19_ADC_FULL_SCALE - DR19_ADC_RAIL_GUARD_COUNTS)) &&
                  DataCenter_NtcAdcToResistanceOhm(
                      ntc1_adc, &ntc1_resistance_ohm) &&
                  NTC_LookupCellResistanceDeciC(
                      ntc1_resistance_ohm, &ntc1_temperature_deci_c);
    sNtc2Valid = ntc2_sampled &&
                  (ntc2_adc > DR19_ADC_RAIL_GUARD_COUNTS) &&
                  (ntc2_adc < (DR19_ADC_FULL_SCALE - DR19_ADC_RAIL_GUARD_COUNTS)) &&
                  DataCenter_NtcAdcToResistanceOhm(
                      ntc2_adc, &ntc2_resistance_ohm) &&
                  NTC_LookupMosResistanceDeciC(
                      ntc2_resistance_ohm, &ntc2_temperature_deci_c);
    if (sNtc1Valid)
    {
        gDataCenter.Sample.cell_temp[0] =
            DataCenter_RoundDeciCToC(ntc1_temperature_deci_c);
    }
    if (sNtc2Valid)
    {
        gDataCenter.FeatTemp.t_mos =
            DataCenter_RoundDeciCToC(ntc2_temperature_deci_c);
    }
    sPb1CurrentRaw = pb1_adc;
    sPb1CurrentVoltageUv = (int32_t)(
        (((uint64_t)pb1_adc * (uint64_t)DR19_ADC_REF_MV * 1000u) +
         (DR19_ADC_FULL_SCALE / 2u)) /
        DR19_ADC_FULL_SCALE);
    pb1_delta_uv = sPb1CurrentVoltageUv - DR19_PB1_CURRENT_ZERO_UV;
    if (pb1_delta_uv >= 0)
    {
        sPb1CurrentMa =
            (pb1_delta_uv + (DR19_PB1_CURRENT_UV_PER_MA / 2L)) /
            DR19_PB1_CURRENT_UV_PER_MA;
    }
    else
    {
        sPb1CurrentMa =
            -(((-pb1_delta_uv) + (DR19_PB1_CURRENT_UV_PER_MA / 2L)) /
              DR19_PB1_CURRENT_UV_PER_MA);
    }
    sPb1CurrentValid = pb1_sampled &&
                       (pb1_adc > DR19_ADC_RAIL_GUARD_COUNTS) &&
                       (pb1_adc <
                        (DR19_ADC_FULL_SCALE - DR19_ADC_RAIL_GUARD_COUNTS));
    sample_tick = sys_gettick();
    if (sNtc1Valid)
    {
        sNtc1SampleTick = sample_tick;
    }
    if (sNtc2Valid)
    {
        sNtc2SampleTick = sample_tick;
    }
    if (sPb1CurrentValid)
    {
        sPb1CurrentSampleTick = sample_tick;
    }
    if (!sNtc1Valid)
    {
        gDataCenter.Sample.cell_temp[0] = 0;
    }
    if (!sNtc2Valid)
    {
        gDataCenter.FeatTemp.t_mos = 0;
    }
}
#endif

static void DataCenter_UpdateFeatures(void)
{
    // 根据已提交的 BQ 电芯样本计算最大/最小/平均电压，供保护表直接使用。
    uint8_t i;
    uint8_t valid_cell_count = 0u;
    uint8_t valid_temp_count = 0u;
    int32_t volt_sum = 0;
    int16_t volt_max = 0;
    int16_t volt_min = 0;
    int8_t temp_max = -128;
    int8_t temp_min = 127;
    int16_t temp_sum = 0;

    if (!DataCenter_IsCellSampleValid())
    {
        gDataCenter.FeatVolt.volt_max = 0;
        gDataCenter.FeatVolt.volt_min = 0;
        gDataCenter.FeatVolt.v_diff_max = 0;
        gDataCenter.FeatVolt.v_sum = 0;
        gDataCenter.FeatVolt.v_avg = 0;
        gDataCenter.FeatVolt.v_max_ch = 0u;
        gDataCenter.FeatVolt.v_min_ch = 0u;
    }
    else
    {
        for (i = 0u; i < sCellSampleCount; i++)
        {
            int16_t v = (int16_t)gDataCenter.Sample.cell_volt[i];

            if (valid_cell_count == 0u)
            {
                volt_max = v;
                volt_min = v;
                gDataCenter.FeatVolt.v_max_ch = i + 1u;
                gDataCenter.FeatVolt.v_min_ch = i + 1u;
            }
            else
            {
                if (v > volt_max)
                {
                    volt_max = v;
                    gDataCenter.FeatVolt.v_max_ch = i + 1u;
                }
                if (v < volt_min)
                {
                    volt_min = v;
                    gDataCenter.FeatVolt.v_min_ch = i + 1u;
                }
            }

            volt_sum += v;
            valid_cell_count++;
        }
    }

    if (valid_cell_count > 0u)
    {
        gDataCenter.FeatVolt.volt_max = volt_max;
        gDataCenter.FeatVolt.volt_min = volt_min;
        gDataCenter.FeatVolt.v_diff_max = volt_max - volt_min;
        gDataCenter.FeatVolt.v_sum = volt_sum;
        gDataCenter.FeatVolt.v_avg = (int16_t)(volt_sum / valid_cell_count);
    }

    if (!sNtc1Valid)
    {
        gDataCenter.FeatTemp.t_max = 0;
        gDataCenter.FeatTemp.t_min = 0;
        gDataCenter.FeatTemp.t_avg = 0;
        gDataCenter.FeatTemp.t_max_ch = 0u;
        gDataCenter.FeatTemp.t_min_ch = 0u;
        return;
    }

    for (i = 0u; (i < DR19_CELL_TEMP_COUNT) && (i < DC_MAX_TEMP_NUM); i++)
    {
        int8_t t = gDataCenter.Sample.cell_temp[i];
        if (valid_temp_count == 0u)
        {
            temp_max = t;
            temp_min = t;
            gDataCenter.FeatTemp.t_max_ch = i + 1u;
            gDataCenter.FeatTemp.t_min_ch = i + 1u;
        }
        else
        {
            if (t > temp_max)
            {
                temp_max = t;
                gDataCenter.FeatTemp.t_max_ch = i + 1u;
            }
            if (t < temp_min)
            {
                temp_min = t;
                gDataCenter.FeatTemp.t_min_ch = i + 1u;
            }
        }
        temp_sum += t;
        valid_temp_count++;
    }

    if (valid_temp_count > 0u)
    {
        gDataCenter.FeatTemp.t_max = temp_max;
        gDataCenter.FeatTemp.t_min = temp_min;
        gDataCenter.FeatTemp.t_avg = (int8_t)(temp_sum / valid_temp_count);
    }
}

/*******************************************************************************************************************
 * @brief       DataCenter_Process
 * @attention   周期同步数据中心内容, 由数据中心统一决定各数据源映射关系.
 *******************************************************************************************************************/
void DataCenter_Process(void)
{
    /* 周期汇总数据：同步本地数据源、计算电压/温度特征，再把 BQ 数据
     * 无效或过期状态映射到 prt_B 和 wire_stat，供遥测与保护查看。 */
    uint16_t safety_faults;

    DataCenter_SyncVersion();


#ifdef MSP_USED_MODULE_ADC
    DataCenter_SyncDR19Adc();
#endif

    DataCenter_UpdateFeatures();

    safety_faults = DataCenter_GetSafetyFaultFlags();
    gDataCenter.FeatDiag.prt_B = safety_faults;
    gDataCenter.FeatTotal.wire_stat &= (uint8_t)~0x03u;
    if ((safety_faults & (DC_SAFETY_FAULT_CELL_INVALID | DC_SAFETY_FAULT_CELL_STALE)) != 0u)
    {
        gDataCenter.FeatTotal.wire_stat |= 0x01u;
    }
    if ((safety_faults & (DC_SAFETY_FAULT_NTC1_RAIL |
                          DC_SAFETY_FAULT_BQ_CURRENT_INVALID |
                          DC_SAFETY_FAULT_BQ_CURRENT_STALE |
                          DC_SAFETY_FAULT_BQ_TEMP_INVALID |
                          DC_SAFETY_FAULT_BQ_TEMP_STALE |
                          DC_SAFETY_FAULT_LOCAL_ADC_STALE)) != 0u)
    {
        gDataCenter.FeatTotal.wire_stat |= 0x02u;
    }
}
