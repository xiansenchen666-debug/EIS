#include "SSP_PROTECT.h"

#include "MSP_GPIO.h"
#include "MSP_INT.h"
#include "SSP_DR19_CONFIG.h"
#include "SSP_INIT_LIST.h"
#include "SSP_MOS.h"
#include "data_center.h"
#include "fsmkernel.h"

/*
 * BQ 数据到保护许可的仲裁层
 * ==========================
 * 数据流：BQ 监控 -> DataCenter 有效/新鲜样本 -> SSP_INIT_LIST 阈值条件
 *       -> 本模块延时与迟滞锁存 -> 充/放电许可 -> SSP_MOS 实际 GPIO。
 *
 * 本模块只计算保护标志和许可，不直接打开 MOS。任何 BQ 数据无效、过期
 * 或 BQ 故障都会使许可为 false。
 */

typedef struct
{
    uint8_t active;
    uint32_t set_count_ms;
    uint32_t release_count_ms;
} tProtectLatch_t;

/* 每个保护 bit 一个独立锁存器。触发阈值持续达到设定延时后才置位；
 * 释放阈值也必须稳定达到释放延时才清除，避免采样噪声导致 MOS 抖动。 */
static tProtectLatch_t sLatch[eSSP_DIAGNOSE_MAX];
static uint32_t sFlags;
static bool sLastProtectActive;
static volatile bool sChargeAllowed;
static volatile bool sDischargeAllowed;
static volatile bool sShortInterruptPending;
static tSSPProtectCudConfig_t sCudConfigBackup;

int32_t gSSP_PROTECT_ChargeCurrentMa;
int32_t gSSP_PROTECT_DischargeCurrentMa;
int32_t gSSP_PROTECT_AbsoluteCurrentMa;
volatile int32_t gSSP_PROTECT_ShortActive;
int32_t gSSP_PROTECT_HardwareOverTemp2Active;

tSSPProtectCudConfig_t gSSP_PROTECT_CudConfig =
{
    SSP_PROTECT_CUD_CONFIG_VERSION,
    SSP_PROTECT_CUD_CONFIG_COUNT,
    0u,
    {
        {DR19_PROTECT_BIT_CELL_OV, SSP_PROTECT_CUD_UNIT_MV, SSP_PROTECT_CUD_ACTION_CHARGE,
         SSP_PROTECT_CUD_FLAG_ALT_RELEASE | SSP_PROTECT_CUD_FLAG_ALT_IMMEDIATE | SSP_PROTECT_CUD_FLAG_ALT_DISCHARGE,
         DR19_SW_OV_SET_MV, DR19_SW_OV_DELAY_MS, DR19_SW_OV_RELEASE_MV, DR19_SW_OV_RELEASE_DELAY_MS,
         DR19_SW_OV_CURRENT_RELEASE_MA, SSP_PROTECT_CUD_UNIT_MA},
        {DR19_PROTECT_BIT_CELL_UV, SSP_PROTECT_CUD_UNIT_MV, SSP_PROTECT_CUD_ACTION_DISCHARGE,
         SSP_PROTECT_CUD_FLAG_ALT_RELEASE | SSP_PROTECT_CUD_FLAG_ALT_IMMEDIATE |
         SSP_PROTECT_CUD_FLAG_ALT_CHARGE | SSP_PROTECT_CUD_FLAG_TRIGGER_LOW,
         DR19_SW_UV_SET_MV, DR19_SW_UV_DELAY_MS, DR19_SW_UV_RELEASE_MV, DR19_SW_UV_RELEASE_DELAY_MS,
         DR19_SW_UV_CURRENT_RELEASE_MA, SSP_PROTECT_CUD_UNIT_MA},
        {DR19_PROTECT_BIT_CHG_OC1, SSP_PROTECT_CUD_UNIT_MA, SSP_PROTECT_CUD_ACTION_CHARGE, 0u,
         DR19_CHG_OC1_SET_MA, DR19_CHG_OC1_DELAY_MS, DR19_CHG_OC1_RELEASE_MA, DR19_CHG_OC1_RELEASE_DELAY_MS,
         0, 0u},
        {DR19_PROTECT_BIT_DSG_OC1, SSP_PROTECT_CUD_UNIT_MA, SSP_PROTECT_CUD_ACTION_DISCHARGE, 0u,
         DR19_DSG_OC1_SET_MA, DR19_DSG_OC1_DELAY_MS, DR19_DSG_OC1_RELEASE_MA, DR19_DSG_OC1_RELEASE_DELAY_MS,
         0, 0u},
        {DR19_PROTECT_BIT_DSG_OC2, SSP_PROTECT_CUD_UNIT_MA, SSP_PROTECT_CUD_ACTION_DISCHARGE, 0u,
         DR19_DSG_OC2_SET_MA, DR19_DSG_OC2_DELAY_MS, DR19_DSG_OC2_RELEASE_MA, DR19_DSG_OC2_RELEASE_DELAY_MS,
         0, 0u},
        {DR19_PROTECT_BIT_SHORT, SSP_PROTECT_CUD_UNIT_DIGITAL, SSP_PROTECT_CUD_ACTION_BOTH,
         SSP_PROTECT_CUD_FLAG_ACTIVE_LOW,
         1, DR19_SHORT_DELAY_MS, 0, DR19_SHORT_RELEASE_DELAY_MS,
         0, 0u},
        {DR19_PROTECT_BIT_CHG_HT1, SSP_PROTECT_CUD_UNIT_C, SSP_PROTECT_CUD_ACTION_CHARGE, 0u,
         DR19_CHG_HIGH_TEMP1_SET_C, DR19_CHG_HIGH_TEMP1_DELAY_MS, DR19_CHG_HIGH_TEMP1_RELEASE_C, DR19_CHG_HIGH_TEMP1_RELEASE_DELAY_MS,
         0, 0u},
        {DR19_PROTECT_BIT_CHG_LT1, SSP_PROTECT_CUD_UNIT_C, SSP_PROTECT_CUD_ACTION_CHARGE,
         SSP_PROTECT_CUD_FLAG_TRIGGER_LOW,
         DR19_CHG_LOW_TEMP1_SET_C, DR19_CHG_LOW_TEMP1_DELAY_MS, DR19_CHG_LOW_TEMP1_RELEASE_C, DR19_CHG_LOW_TEMP1_RELEASE_DELAY_MS,
         0, 0u},
        {DR19_PROTECT_BIT_DSG_HT1, SSP_PROTECT_CUD_UNIT_C, SSP_PROTECT_CUD_ACTION_DISCHARGE, 0u,
         DR19_DSG_HIGH_TEMP1_SET_C, DR19_DSG_HIGH_TEMP1_DELAY_MS, DR19_DSG_HIGH_TEMP1_RELEASE_C, DR19_DSG_HIGH_TEMP1_RELEASE_DELAY_MS,
         0, 0u},
        {DR19_PROTECT_BIT_HW_OT2, SSP_PROTECT_CUD_UNIT_DIGITAL, SSP_PROTECT_CUD_ACTION_CHARGE, 0u,
         1, DR19_HW_OT2_SET_DELAY_MS, 0, DR19_HW_OT2_RELEASE_DELAY_MS,
         0, 0u},
        {DR19_PROTECT_BIT_DSG_LT1, SSP_PROTECT_CUD_UNIT_C, SSP_PROTECT_CUD_ACTION_DISCHARGE,
         SSP_PROTECT_CUD_FLAG_TRIGGER_LOW,
         DR19_DSG_LOW_TEMP1_SET_C, DR19_DSG_LOW_TEMP1_DELAY_MS, DR19_DSG_LOW_TEMP1_RELEASE_C, DR19_DSG_LOW_TEMP1_RELEASE_DELAY_MS,
         0, 0u},
    }
};

static bool Protect_IsConfigItemValid(uint8_t index,
                                      const tSSPProtectCudItem_t *item)
{
    static const uint8_t units[SSP_PROTECT_CUD_CONFIG_COUNT] =
    {
        SSP_PROTECT_CUD_UNIT_MV, SSP_PROTECT_CUD_UNIT_MV,
        SSP_PROTECT_CUD_UNIT_MA, SSP_PROTECT_CUD_UNIT_MA,
        SSP_PROTECT_CUD_UNIT_MA, SSP_PROTECT_CUD_UNIT_DIGITAL,
        SSP_PROTECT_CUD_UNIT_C, SSP_PROTECT_CUD_UNIT_C,
        SSP_PROTECT_CUD_UNIT_C, SSP_PROTECT_CUD_UNIT_DIGITAL,
        SSP_PROTECT_CUD_UNIT_C
    };
    static const uint8_t actions[SSP_PROTECT_CUD_CONFIG_COUNT] =
    {
        SSP_PROTECT_CUD_ACTION_CHARGE, SSP_PROTECT_CUD_ACTION_DISCHARGE,
        SSP_PROTECT_CUD_ACTION_CHARGE, SSP_PROTECT_CUD_ACTION_DISCHARGE,
        SSP_PROTECT_CUD_ACTION_DISCHARGE, SSP_PROTECT_CUD_ACTION_BOTH,
        SSP_PROTECT_CUD_ACTION_CHARGE, SSP_PROTECT_CUD_ACTION_CHARGE,
        SSP_PROTECT_CUD_ACTION_DISCHARGE, SSP_PROTECT_CUD_ACTION_CHARGE,
        SSP_PROTECT_CUD_ACTION_DISCHARGE
    };
    static const uint8_t flags[SSP_PROTECT_CUD_CONFIG_COUNT] =
    {
        SSP_PROTECT_CUD_FLAG_ALT_RELEASE | SSP_PROTECT_CUD_FLAG_ALT_IMMEDIATE |
            SSP_PROTECT_CUD_FLAG_ALT_DISCHARGE,
        SSP_PROTECT_CUD_FLAG_ALT_RELEASE | SSP_PROTECT_CUD_FLAG_ALT_IMMEDIATE |
            SSP_PROTECT_CUD_FLAG_ALT_CHARGE | SSP_PROTECT_CUD_FLAG_TRIGGER_LOW,
        0u, 0u, 0u, SSP_PROTECT_CUD_FLAG_ACTIVE_LOW,
        0u, SSP_PROTECT_CUD_FLAG_TRIGGER_LOW, 0u, 0u,
        SSP_PROTECT_CUD_FLAG_TRIGGER_LOW
    };
    bool trigger_low;

    if ((item == NULL) || (index >= SSP_PROTECT_CUD_CONFIG_COUNT) ||
        (item->bit != index) || (item->unit != units[index]) ||
        (item->action != actions[index]) || (item->flags != flags[index]))
    {
        return false;
    }

    if (item->unit == SSP_PROTECT_CUD_UNIT_DIGITAL)
    {
        return ((index == DR19_PROTECT_BIT_SHORT) &&
                (item->set_threshold == 1) && (item->release_threshold == 0)) ||
               ((index == DR19_PROTECT_BIT_HW_OT2) &&
                (item->set_threshold == 1) && (item->release_threshold == 0));
    }
    if (item->unit == SSP_PROTECT_CUD_UNIT_MV)
    {
        if ((item->set_threshold < 2000) || (item->set_threshold > 5000) ||
            (item->release_threshold < 2000) || (item->release_threshold > 5000))
        {
            return false;
        }
    }
    else if (item->unit == SSP_PROTECT_CUD_UNIT_MA)
    {
        if ((item->set_threshold < 0) || (item->set_threshold > 100000) ||
            (item->release_threshold < 0) || (item->release_threshold > 100000))
        {
            return false;
        }
    }
    else if (item->unit == SSP_PROTECT_CUD_UNIT_C)
    {
        if ((item->set_threshold < -50) || (item->set_threshold > 120) ||
            (item->release_threshold < -50) || (item->release_threshold > 120))
        {
            return false;
        }
    }
    else
    {
        return false;
    }

    trigger_low = (item->flags & SSP_PROTECT_CUD_FLAG_TRIGGER_LOW) != 0u;
    if (trigger_low ? (item->set_threshold >= item->release_threshold) :
                      (item->set_threshold <= item->release_threshold))
    {
        return false;
    }
    if ((item->flags & SSP_PROTECT_CUD_FLAG_ALT_RELEASE) != 0u)
    {
        if ((item->alternative_release_unit != SSP_PROTECT_CUD_UNIT_MA) ||
            (item->alternative_release_threshold < 0) ||
            (item->alternative_release_threshold > 100000))
        {
            return false;
        }
    }
    else if ((item->alternative_release_threshold != 0) ||
             (item->alternative_release_unit != 0u))
    {
        return false;
    }
    return true;
}

static bool Protect_IsConfigValid(const tSSPProtectCudConfig_t *config)
{
    uint8_t i;

    if ((config == NULL) ||
        (config->version != SSP_PROTECT_CUD_CONFIG_VERSION) ||
        (config->count != SSP_PROTECT_CUD_CONFIG_COUNT) ||
        (config->reserved != 0u))
    {
        return false;
    }
    for (i = 0u; i < SSP_PROTECT_CUD_CONFIG_COUNT; i++)
    {
        if (!Protect_IsConfigItemValid(i, &config->item[i]))
        {
            return false;
        }
    }
    return true;
}

void SSP_PROTECT_CudConfigWriteBegin(void)
{
    sCudConfigBackup = gSSP_PROTECT_CudConfig;
}

void SSP_PROTECT_CudConfigWriteComplete(void)
{
    uint8_t i;

    if (!Protect_IsConfigValid(&gSSP_PROTECT_CudConfig))
    {
        gSSP_PROTECT_CudConfig = sCudConfigBackup;
        return;
    }
    for (i = 0u; i < (uint8_t)eSSP_DIAGNOSE_MAX; i++)
    {
        sLatch[i].set_count_ms = 0u;
        sLatch[i].release_count_ms = 0u;
    }
}

void SSP_PROTECT_ShortOcIsr(void)
{
    /* PB2 is low-active. Close both MOS paths immediately; the periodic
     * latch blocks them until PB2 has stayed high for the recovery delay. */
    sShortInterruptPending = true;
    gSSP_PROTECT_ShortActive = 1;
    sFlags |= (1UL << DR19_PROTECT_BIT_SHORT);
    sChargeAllowed = false;
    sDischargeAllowed = false;
    SSP_MOS_EmergencyOffFromIsr();
}

static void Protect_SetBit(uint8_t bit, bool set)
{
    if (set)
    {
        sFlags |= (1UL << bit);
    }
    else
    {
        sFlags &= ~(1UL << bit);
    }
}

static int32_t Protect_ReadValue(const tDiagnoseList_t *item)
{
    // 按保护表声明的数据类型读取统一的 int32 比较值，也支持位域数据源。
    if ((item == NULL) || (item->DataPoint == NULL))
    {
        return 0;
    }

    switch (item->DataSize)
    {
        case DST_UINT8:
            return (int32_t)(*(const uint8_t *)item->DataPoint);
        case DST_UINT16:
            return (int32_t)(*(const uint16_t *)item->DataPoint);
        case DST_UINT32:
            return (int32_t)(*(const uint32_t *)item->DataPoint);
        case DST_INT8:
            return (int32_t)(*(const int8_t *)item->DataPoint);
        case DST_INT16:
            return (int32_t)(*(const int16_t *)item->DataPoint);
        case DST_INT32:
            return *(const int32_t *)item->DataPoint;
        default:
            if ((uint8_t)item->DataSize <= (uint8_t)DST_BIT15)
            {
                return ((*(const uint16_t *)item->DataPoint) & (1u << (uint8_t)item->DataSize)) ? 1 : 0;
            }
            return 0;
    }
}

static bool Protect_UpdateByItem(const tDiagnoseList_t *item,
                                 int32_t value,
                                 uint32_t period_ms)
{
    uint8_t bit;
    tProtectLatch_t *latch;
    const tSSPProtectCudItem_t *config;
    int32_t release_value;
    bool set_threshold_hit;
    bool release_threshold_hit;
    bool sample_valid;
    bool direction_allows_set;
    bool release_immediate;

    if ((item == NULL) || (item->Prt_Number >= eSSP_DIAGNOSE_MAX))
    {
        return false;
    }

    bit = item->Prt_Number;
    latch = &sLatch[bit];
    config = &gSSP_PROTECT_CudConfig.item[bit];
    release_value = value;
    direction_allows_set = true;

    switch (bit)
    {
        case DR19_PROTECT_BIT_CELL_OV:
        case DR19_PROTECT_BIT_CELL_UV:
            sample_valid = DataCenter_IsCellSampleFresh();
            break;
        case DR19_PROTECT_BIT_CHG_OC1:
        case DR19_PROTECT_BIT_DSG_OC1:
        case DR19_PROTECT_BIT_DSG_OC2:
            sample_valid = DataCenter_IsCurrentSampleFreshValid();
            release_value = gSSP_PROTECT_AbsoluteCurrentMa;
            break;
        case DR19_PROTECT_BIT_CHG_HT1:
        case DR19_PROTECT_BIT_DSG_HT1:
            sample_valid = ((DataCenter_GetFreshNtcMask() & 1u) != 0u) &&
                           DataCenter_IsBqCellTempSampleFreshValid();
            direction_allows_set =
                DataCenter_IsCurrentSampleFreshValid() &&
                (((bit == DR19_PROTECT_BIT_CHG_HT1) &&
                  (gSSP_PROTECT_ChargeCurrentMa >=
                   DR19_TEMP_DIRECTION_CURRENT_MA)) ||
                 ((bit == DR19_PROTECT_BIT_DSG_HT1) &&
                  (gSSP_PROTECT_DischargeCurrentMa >=
                   DR19_TEMP_DIRECTION_CURRENT_MA)));
            /* NTC2 is diagnostic-only; use cell temperatures for MOS protection. */
            value = gDataCenter.FeatTemp.t_max;
            if (DataCenter_GetBqCellTempC() > value)
            {
                value = DataCenter_GetBqCellTempC();
            }
            release_value = value;
            break;
        case DR19_PROTECT_BIT_CHG_LT1:
        case DR19_PROTECT_BIT_DSG_LT1:
            sample_valid = ((DataCenter_GetFreshNtcMask() & 1u) != 0u) &&
                           DataCenter_IsBqCellTempSampleFreshValid();
            direction_allows_set =
                DataCenter_IsCurrentSampleFreshValid() &&
                (((bit == DR19_PROTECT_BIT_CHG_LT1) &&
                  (gSSP_PROTECT_ChargeCurrentMa >=
                   DR19_TEMP_DIRECTION_CURRENT_MA)) ||
                 ((bit == DR19_PROTECT_BIT_DSG_LT1) &&
                  (gSSP_PROTECT_DischargeCurrentMa >=
                   DR19_TEMP_DIRECTION_CURRENT_MA)));
            if (DataCenter_GetBqCellTempC() < value)
            {
                value = DataCenter_GetBqCellTempC();
            }
            release_value = value;
            break;
        default:
            sample_valid = true;
            break;
    }

    if (config->unit == SSP_PROTECT_CUD_UNIT_DIGITAL)
    {
        set_threshold_hit =
            sample_valid && direction_allows_set && (value != 0);
        release_threshold_hit = sample_valid && (value == 0);
    }
    else if ((config->flags & SSP_PROTECT_CUD_FLAG_TRIGGER_LOW) != 0u)
    {
        set_threshold_hit = sample_valid && direction_allows_set &&
                            (value <= config->set_threshold);
        release_threshold_hit = sample_valid &&
                                (release_value >= config->release_threshold);
    }
    else
    {
        set_threshold_hit = sample_valid && direction_allows_set &&
                            (value >= config->set_threshold);
        release_threshold_hit = sample_valid &&
                                (release_value <= config->release_threshold);
    }

    release_immediate = false;
    if ((config->flags & SSP_PROTECT_CUD_FLAG_ALT_RELEASE) != 0u)
    {
        if (((config->flags & SSP_PROTECT_CUD_FLAG_ALT_CHARGE) != 0u) &&
            DataCenter_IsCurrentSampleFreshValid() &&
            (gSSP_PROTECT_ChargeCurrentMa >= config->alternative_release_threshold))
        {
            release_immediate = true;
        }
        if (((config->flags & SSP_PROTECT_CUD_FLAG_ALT_DISCHARGE) != 0u) &&
            DataCenter_IsCurrentSampleFreshValid() &&
            (gSSP_PROTECT_DischargeCurrentMa >= config->alternative_release_threshold))
        {
            release_immediate = true;
        }
    }

    if (!latch->active)
    {
        if (set_threshold_hit)
        {
            latch->set_count_ms += period_ms;
            if (latch->set_count_ms >= (uint32_t)config->set_delay_ms)
            {
                latch->active = 1u;
                latch->release_count_ms = 0u;
                if (item->Warning.Hook != NULL)
                {
                    item->Warning.Hook();
                }
            }
        }
        else
        {
            latch->set_count_ms = 0u;
        }
    }
    else
    {
        if (item->ReleaseEnable && release_immediate)
        {
            latch->active = 0u;
            latch->set_count_ms = 0u;
            latch->release_count_ms = 0u;
            if (item->Release.Hook != NULL)
            {
                item->Release.Hook();
            }
        }
        else if (item->ReleaseEnable && release_threshold_hit)
        {
            latch->release_count_ms += period_ms;
            if (latch->release_count_ms >= (uint32_t)config->release_delay_ms)
            {
                latch->active = 0u;
                latch->set_count_ms = 0u;
                if (item->Release.Hook != NULL)
                {
                    item->Release.Hook();
                }
            }
        }
        else
        {
            latch->release_count_ms = 0u;
        }
    }

    Protect_SetBit(bit, latch->active != 0u);
    return latch->active != 0u;
}

static int32_t Protect_GetChargeCurrentMa(void)
{
    int32_t current_ma = DataCenter_GetBqProtectionCurrentMa();

    return (current_ma > 0) ? current_ma : 0;
}

static int32_t Protect_GetDischargeCurrentMa(void)
{
    int32_t current_ma = DataCenter_GetBqProtectionCurrentMa();

    // 与充电方向相反的电流统一换算为正值，供放电过流保护直接比较。
    return (current_ma < 0) ? -current_ma : 0;
}

static int32_t Protect_GetAbsoluteCurrentMa(void)
{
    int32_t current_ma = DataCenter_GetBqProtectionCurrentMa();

    if (current_ma == INT32_MIN)
    {
        return INT32_MAX;
    }
    return (current_ma < 0) ? -current_ma : current_ma;
}

static void Protect_UpdatePermissions(void)
{
    /* 先检查全部安全输入，再按保护 bit 分别生成充/放电许可。
     * 充电与放电屏蔽的故障集合不同，例如 OV 只禁止充电、UV 只禁止放电。 */
    bool safety_inputs_ok = DataCenter_AreMosSafetyInputsValid();

    // 此处只计算许可，实际 MOS GPIO 始终由 SSP_MOS 单独管理。
    sChargeAllowed = safety_inputs_ok &&
                     ((sFlags & ((1UL << DR19_PROTECT_BIT_CELL_OV) |
                                 (1UL << DR19_PROTECT_BIT_CHG_OC1) |
                                 (1UL << DR19_PROTECT_BIT_CHG_HT1) |
                                 (1UL << DR19_PROTECT_BIT_CHG_LT1) |
                                 (1UL << DR19_PROTECT_BIT_SHORT) |
                                 (1UL << DR19_PROTECT_BIT_HW_OT2))) == 0u);

    sDischargeAllowed = safety_inputs_ok &&
                        ((sFlags & ((1UL << DR19_PROTECT_BIT_CELL_UV) |
                                    (1UL << DR19_PROTECT_BIT_DSG_HT1) |
                                    (1UL << DR19_PROTECT_BIT_DSG_OC1) |
                                    (1UL << DR19_PROTECT_BIT_DSG_OC2) |
                                    (1UL << DR19_PROTECT_BIT_SHORT) |
                                    (1UL << DR19_PROTECT_BIT_DSG_LT1))) == 0u);

}

static void Protect_NotifyFsmOnEdge(void)
{
    bool protect_active = (sFlags != 0u);

    // FSM 只需要保护总状态的进入/退出沿，不在每个轮询周期重复发事件。
    if (protect_active && !sLastProtectActive)
    {
        fsmTrigerEvent(Event_Protect_Enter);
    }
    else if (!protect_active && sLastProtectActive)
    {
        fsmTrigerEvent(Event_Protect_Release);
    }

    sLastProtectActive = protect_active;
}

void SSP_PROTECT_Init(void)
{
    // 清除软件锁存，但默认充/放电许可为 false，完成安全数据采集后再开放。
    uint8_t i;

    for (i = 0u; i < (uint8_t)(sizeof(sLatch) / sizeof(sLatch[0])); i++)
    {
        sLatch[i].active = 0u;
        sLatch[i].set_count_ms = 0u;
        sLatch[i].release_count_ms = 0u;
    }

    sFlags = 0u;
    sLastProtectActive = false;
    sChargeAllowed = false;
    sDischargeAllowed = false;
    gSSP_PROTECT_ChargeCurrentMa = 0;
    gSSP_PROTECT_DischargeCurrentMa = 0;
    gSSP_PROTECT_AbsoluteCurrentMa = 0;
    gSSP_PROTECT_ShortActive = 0;
    sShortInterruptPending = false;

    MSP_INT_Init(eMSP_INT_SHORT_OC);
    gSSP_PROTECT_ShortActive = MSP_INT_ConnectCheck(eMSP_INT_SHORT_OC) ? 1 : 0;
    MSP_GPIO_Init(eMSP_GPIO_HW_OT2_DET);
    gSSP_PROTECT_HardwareOverTemp2Active =
        (MSP_GPIO_Read(eMSP_GPIO_HW_OT2_DET) != 0u) ? 1 : 0;
    Protect_UpdatePermissions();
}

void SSP_PROTECT_Process(void)
{
    /* 20 ms 周期处理：更新电流 -> 扫描全部保护表 -> 更新 prt_A
     * -> 发送 FSM 边沿事件 -> 重新计算 MOS 许可。SSP_MOS 紧接着应用许可。 */
    const uint32_t period_ms = DR19_PROTECT_PROCESS_PERIOD_MS;
    bool short_interrupt_pending;
    uint8_t i;

    // 所有软件保护在同一次遍历中更新，保证标志字、诊断和 FSM 事件一致。
    gSSP_PROTECT_ChargeCurrentMa = Protect_GetChargeCurrentMa();
    gSSP_PROTECT_DischargeCurrentMa = Protect_GetDischargeCurrentMa();
    gSSP_PROTECT_AbsoluteCurrentMa = Protect_GetAbsoluteCurrentMa();
    gSSP_PROTECT_HardwareOverTemp2Active =
        (MSP_GPIO_Read(eMSP_GPIO_HW_OT2_DET) != 0u) ? 1 : 0;
    short_interrupt_pending = sShortInterruptPending;
    sShortInterruptPending = false;
    gSSP_PROTECT_ShortActive =
        (short_interrupt_pending || MSP_INT_ConnectCheck(eMSP_INT_SHORT_OC)) ? 1 : 0;

    for (i = 0u; i < (uint8_t)eSSP_DIAGNOSE_MAX; i++)
    {
        const tDiagnoseList_t *item = &gSSP_DIAGNOSE_PL[i];
        (void)Protect_UpdateByItem(item, Protect_ReadValue(item), period_ms);
    }

    gDataCenter.FeatDiag.prt_A = (uint16_t)(sFlags & 0xFFFFu);
    Protect_NotifyFsmOnEdge();
    Protect_UpdatePermissions();
}

uint32_t SSP_PROTECT_GetFlags(void)
{
    return sFlags;
}

bool SSP_PROTECT_IsChargeAllowed(void)
{
    return sChargeAllowed;
}

bool SSP_PROTECT_IsDischargeAllowed(void)
{
    return sDischargeAllowed;
}

bool SSP_PROTECT_GetFlag(uint8_t bit)
{
    if (bit >= 32u)
    {
        return false;
    }
    return ((sFlags & (1UL << bit)) != 0u);
}
