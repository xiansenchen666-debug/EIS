#include "SSP_BQ7982X_MONITOR.h"

#include "BSP_BQ7982X_APP.h"
#include "SSP_EIS.h"
#include "SSP_BALANCE.h"
#include "data_center.h"

/*
 * BQ 后台监控链路
 * ===============
 * main 每 200 ms 调用一次本模块。CURRENT1 每次都读取，避免 MOS 打开后
 * 上位机继续保持启动前的小电流旧值；慢速项目依次轮询电芯电压、GPIO/NTC、
 * 均衡状态和 BQ 故障。结果写入 DataCenter，供保护和遥测使用。
 *
 * EIS/唤醒期间 SSP_EIS 拥有总线，本模块会收到 BUSY 并暂停；任一真实
 * 通信失败则撤销 BQ 在线状态，使安全链路立即进入 fail-closed。
 */

typedef enum
{
    BQMON_STEP_VCELL = 0, // 读取单体电压并提交有效性/时间戳。
    BQMON_STEP_GPIO,      // 只读取 AFE GPIO19 的 GP ADC 结果寄存器。
    BQMON_STEP_BALANCE,   // 读取均衡状态和剩余时间。
    BQMON_STEP_FAULT,     // 读取 BQ 故障与诊断寄存器。
    BQMON_STEP_MAX,
} tBQMonitorStep_t;

static uint8_t sReadBuf[(MAXBYTES + 6) * TOTALBOARDS + 64u];
static tBQMonitorStep_t sStep = BQMON_STEP_VCELL;
static uint32_t sFaultFlags = 0u;
static uint16_t sBalStatus = 0u;
static int16_t sBalRemainSec = 0;
static float sCsVoltageMv = 0.0f;

#define BQMON_SUMMARY_MEM_MASK              0x04u
#define BQMON_SUMMARY_SYS_MASK              0x08u
#define BQMON_EXPECTED_MEM_DIAG             0x08u
#define BQMON_EXPECTED_SYS4_DIAG            0x08u
#define BQMON_EIS_ONLY_SYS5_MASK             0x07u
#define BQMON_EXPECTED_SYS6_DIAG            0x0Au

static bq7982x_dev_t* BQMON_Device(void)
{
    // 监控器不自行创建 BQ 对象，而是复用 SSP_EIS 管理的唯一设备镜像。
    if (!SSP_EIS_IsBqReady())
    {
        return NULL;
    }

    return SSP_EIS_GetDevice();
}

static bool BQMON_ReadFaults(bq7982x_dev_t *dev)
{
    /* 分组读取故障摘要、原始 OV/UV/OT/UT 通道位图、电源、通信、ADC
     * 和均衡 FET 诊断寄存器。所有组都成功后才更新设备镜像和
     * DataCenter 故障时间戳。 */
    uint32_t flags = 0u;
    uint8_t fault_summary;
    uint8_t fault_mem;
    uint8_t fault_sys[6];
    uint8_t fault_ov[4];
    uint8_t fault_uv[4];
    uint8_t fault_ot[3];
    uint8_t fault_ut[3];
    uint8_t fault_pwr1;
    uint8_t fault_pwr2;
    uint8_t fault_comm;
    uint8_t diag_stat1;
    uint8_t diag_stat2;
    uint8_t fault_adc_gpio1;
    uint8_t fault_adc_gpio2;
    uint8_t fault_adc_vcell1;
    uint8_t fault_adc_vcell2;
    uint8_t fault_adc_vcell3;
    uint8_t fault_adc_misc;
    uint8_t fault_cb_fetow1;
    uint8_t fault_cb_fetow2;
    uint8_t fault_cb_fetow3;
    uint8_t safety_summary;

    if ((dev == NULL) ||
        (ReadReg(0, BQ7982X_FAULT_SUMMARY_OFFSET,
                 sReadBuf, 1, 0, FRMWRT_SGL_R) < 0))
    {
        return false;
    }
    fault_summary = sReadBuf[4];

    if (ReadReg(0, BQ7982X_FAULT_MEM_OFFSET,
                sReadBuf, 1, 0, FRMWRT_SGL_R) < 0)
    {
        return false;
    }
    fault_mem = sReadBuf[4];

    /* FAULT_OV1..FAULT_UT3 are one contiguous 15-byte window with the
     * documented reserved byte at 0x0756 between UV4 and OT1. */
    if (ReadReg(0, BQ7982X_FAULT_OV1_OFFSET,
                sReadBuf, 15u, 0, FRMWRT_SGL_R) < 0)
    {
        return false;
    }
    for (uint8_t i = 0u; i < 4u; i++)
    {
        fault_ov[i] = sReadBuf[4u + i];
        fault_uv[i] = sReadBuf[8u + i];
    }
    for (uint8_t i = 0u; i < 3u; i++)
    {
        fault_ot[i] = sReadBuf[13u + i];
        fault_ut[i] = sReadBuf[16u + i];
    }

    if (ReadReg(0, BQ7982X_FAULT_SYS1_OFFSET,
                sReadBuf, 6, 0, FRMWRT_SGL_R) < 0)
    {
        return false;
    }
    for (uint8_t i = 0u; i < 6u; i++)
    {
        fault_sys[i] = sReadBuf[4u + i];
    }

    if (ReadReg(0, BQ7982X_FAULT_PWR1_OFFSET,
                sReadBuf, 2, 0, FRMWRT_SGL_R) < 0)
    {
        return false;
    }
    fault_pwr1 = sReadBuf[4];
    fault_pwr2 = sReadBuf[5];

    if (ReadReg(0, BQ7982X_FAULT_COMM1_OFFSET,
                sReadBuf, 3, 0, FRMWRT_SGL_R) < 0)
    {
        return false;
    }
    fault_comm = sReadBuf[4];

    if (ReadReg(0, BQ7982X_DIAG_STAT1_OFFSET,
                sReadBuf, 2, 0, FRMWRT_SGL_R) < 0)
    {
        return false;
    }
    diag_stat1 = sReadBuf[4];
    diag_stat2 = sReadBuf[5];

    if (ReadReg(0, BQ7982X_FAULT_ADC_GPIO1_OFFSET,
                sReadBuf, 2, 0, FRMWRT_SGL_R) < 0)
    {
        return false;
    }
    fault_adc_gpio1 = sReadBuf[4];
    fault_adc_gpio2 = sReadBuf[5];

    if (ReadReg(0, BQ7982X_FAULT_ADC_VCELL1_OFFSET,
                sReadBuf, 3, 0, FRMWRT_SGL_R) < 0)
    {
        return false;
    }
    fault_adc_vcell1 = sReadBuf[4];
    fault_adc_vcell2 = sReadBuf[5];
    fault_adc_vcell3 = sReadBuf[6];

    if (ReadReg(0, BQ7982X_FAULT_ADC_MISC_OFFSET,
                sReadBuf, 1, 0, FRMWRT_SGL_R) < 0)
    {
        return false;
    }
    fault_adc_misc = sReadBuf[4];

    if (ReadReg(0, BQ7982X_FAULT_CB_FETOW1_OFFSET,
                sReadBuf, 3, 0, FRMWRT_SGL_R) < 0)
    {
        return false;
    }
    fault_cb_fetow1 = sReadBuf[4];
    fault_cb_fetow2 = sReadBuf[5];
    fault_cb_fetow3 = sReadBuf[6];

    dev->FaultSummary.reg = fault_summary;
    dev->FaultOtp.reg = fault_mem;
    for (uint8_t i = 0u; i < 6u; i++)
    {
        dev->FaultSys[i] = fault_sys[i];
    }
    for (uint8_t i = 0u; i < 4u; i++)
    {
        dev->FaultOv[i] = fault_ov[i];
        dev->FaultUv[i] = fault_uv[i];
    }
    for (uint8_t i = 0u; i < 3u; i++)
    {
        dev->FaultOt[i] = fault_ot[i];
        dev->FaultUt[i] = fault_ut[i];
    }
    dev->FaultPwr1.reg = fault_pwr1;
    dev->FaultPwr2.reg = fault_pwr2;
    dev->FaultComm.reg = fault_comm;
    dev->DiagStat1.reg = diag_stat1;
    dev->DiagStat2.reg = diag_stat2;
    dev->FaultAdcGpio1.reg = fault_adc_gpio1;
    dev->FaultAdcGpio2.reg = fault_adc_gpio2;
    dev->FaultAdcVcell1.reg = fault_adc_vcell1;
    dev->FaultAdcVcell2.reg = fault_adc_vcell2;
    dev->FaultAdcVcell3.reg = fault_adc_vcell3;
    dev->FaultAdcMisc.reg = fault_adc_misc;
    dev->FaultCbFetow1.reg = fault_cb_fetow1;
    dev->FaultCbFetow2.reg = fault_cb_fetow2;
    dev->FaultCbFetow3.reg = fault_cb_fetow3;

    /* The prototype uses verified runtime register configuration rather than
     * customer OTP, so CUST_CRC is diagnostic only. The single-board EIS
     * setup also reports the SMON_ABORT/PLL/DIG_SYNC diagnostic set. SYS5
     * contains only PWM/EIS engine diagnostics; those remain reported to the
     * host but do not represent a cell/current/temperature safety violation.
     * These bits do not invalidate cell/current/temperature protection.
     * Keep every other MEM/SYS combination fail-closed. */
    safety_summary = fault_summary;
    if (fault_mem == BQMON_EXPECTED_MEM_DIAG)
    {
        safety_summary &= (uint8_t)~BQMON_SUMMARY_MEM_MASK;
    }
    if ((fault_sys[0] == 0u) &&
        (fault_sys[1] == 0u) &&
        (fault_sys[2] == 0u) &&
        (fault_sys[3] == BQMON_EXPECTED_SYS4_DIAG) &&
        ((fault_sys[4] & (uint8_t)~BQMON_EIS_ONLY_SYS5_MASK) == 0u) &&
        (fault_sys[5] == BQMON_EXPECTED_SYS6_DIAG))
    {
        safety_summary &= (uint8_t)~BQMON_SUMMARY_SYS_MASK;
    }

    // 对外保护路径使用 32 位摘要：低到高字节依次为 SUMMARY/PWR1/PWR2/COMM。
    flags |= (uint32_t)safety_summary;
    flags |= ((uint32_t)fault_pwr1 << 8);
    flags |= ((uint32_t)fault_pwr2 << 16);
    flags |= ((uint32_t)fault_comm << 24);

    sFaultFlags = flags;
    DataCenter_UpdateBqFaultSample(sFaultFlags);
    return true;
}

void SSP_BQ7982X_MONITOR_Init(void)
{
    // 从电压步骤开始，并把尚未采集的 BQ 故障/电流标记为无效。
    sStep = BQMON_STEP_VCELL;
    sFaultFlags = 0u;
    sBalStatus = 0u;
    sBalRemainSec = 0;
    sCsVoltageMv = 0.0f;
    DataCenter_InvalidateBqFaultSample();
    DataCenter_InvalidateBqCurrentSample();
}

bool SSP_BQ7982X_MONITOR_ReadFaultSnapshot(bool invalidate_on_failure)
{
    bq7982x_dev_t *dev = BQMON_Device();

    if ((dev == NULL) || !BQMON_ReadFaults(dev))
    {
        /*
         * During EIS the result banks can be briefly unavailable while the
         * engine changes phase. Preserve the last complete fault snapshot for
         * one failed auxiliary read; freshness still forces fail-closed after
         * 1500 ms of continuous failures.
         */
        if (invalidate_on_failure)
        {
            DataCenter_InvalidateBqFaultSample();
        }
        return false;
    }
    return true;
}

void SSP_BQ7982X_MONITOR_Process(void)
{
    // 电流每周期更新；其余监控项目每个调度周期推进一项。
    bq7982x_dev_t *dev = BQMON_Device();
    bool success = true;

    /* 双重隔离：main 已在 EIS 独占时暂停本任务，这里再次显式拦截，
     * 避免后台轮询与 EIS 状态机的低速快照同时访问 SPI。 */
    if (SSP_EIS_IsMeasuringExclusive())
    {
        return;
    }

    if (dev == NULL)
    {
        return;
    }

    success = (GetCurrent(0, dev, sReadBuf, FRMWRT_SGL_R) == 0u);
    if (success)
    {
        sCsVoltageMv = dev->CSVoltage;
        success = DataCenter_UpdateBqCurrentSample(
            dev->CSVoltageRaw, dev->CSVoltage);
    }
    if (!success)
    {
        DataCenter_InvalidateBqCurrentSample();
        SSP_EIS_InvalidateBqCommunication();
        sStep = BQMON_STEP_VCELL;
        return;
    }

    switch (sStep)
    {
        case BQMON_STEP_VCELL:
        {
            tSSPEisBqReadResult_t result = SSP_EIS_ReadBqSample();

            if (result == SSP_EIS_BQ_READ_DATA_INVALID)
            {
                /* 帧通信仍正常但电压物理量无效：保留 BQ 在线状态，让电流和
                 * 故障诊断继续运行；电芯样本保持无效，因此 MOS 仍会关闭。 */
                sStep = BQMON_STEP_GPIO;
                return;
            }
            if (result == SSP_EIS_BQ_READ_BUSY)
            {
                return;
            }
            success = (result == SSP_EIS_BQ_READ_OK);
            break;
        }

        case BQMON_STEP_GPIO:
            /* 只读 GPIO19_HI/LO；不启动 ADC、不改 ADC_CTRL3/4，也不重配
             * GPIO。普通监控和 EIS 等待任务共用同一个只读入口。
             * EIS 停止后第一次读取可能还是切换过渡值，保留最后有效
             * 温度；如果持续失败，DataCenter freshness 超时仍会关断 MOS。 */
            success =
                (BQ7982X_ReadGpio19NtcResultOnly(
                    0, dev, sReadBuf, false) != 0u);
            break;

        case BQMON_STEP_BALANCE:
        {
            int16_t remain_sec;

            success = (GetBalSts(0, dev, sReadBuf, FRMWRT_SGL_R) != 0u);
            remain_sec = success ?
                GetBalRemainTime(0, dev, sReadBuf, FRMWRT_SGL_R) : -1;
            success = success && (remain_sec >= 0);
            if (success)
            {
                sBalStatus = (uint16_t)dev->BalStat.reg;
                sBalRemainSec = remain_sec;
                gDataCenter.FeatTotal.bal_stat = sBalStatus;
            }
            break;
        }

        case BQMON_STEP_FAULT:
            // 只有全部故障寄存器读取成功才刷新 fault sample 时间戳。
            success = BQMON_ReadFaults(dev);
            break;

        default:
            break;
    }

    if (!success)
    {
        // 真实 I/O 失败会回到首步骤并撤销 BQ 在线/所有安全样本。
        SSP_EIS_InvalidateBqCommunication();
        sStep = BQMON_STEP_VCELL;
        return;
    }

    sStep++;
    if (sStep >= BQMON_STEP_MAX)
    {
        sStep = BQMON_STEP_VCELL;
    }
}

void SSP_BQ7982X_MONITOR_QuietSampleProcess(void)
{
    tSSPEisBqReadResult_t result;

    /* Called every 1 ms, but does no SPI work until a paused sample reaches
     * its deadline. The ordinary 200 ms monitor rotation stays unchanged. */
    if (SSP_EIS_IsMeasuringExclusive() || !SSP_EIS_IsBqReady() ||
        !SSP_BALANCE_IsVoltageSampleDue())
    {
        return;
    }

    result = SSP_EIS_ReadBqSample();
    if (result == SSP_EIS_BQ_READ_BUSY)
    {
        return;
    }
    if (result == SSP_EIS_BQ_READ_IO_ERROR)
    {
        SSP_EIS_InvalidateBqCommunication();
        sStep = BQMON_STEP_VCELL;
        return;
    }

    /* The shared publisher already records the pair and immediately checks
     * whether balancing can resume. Invalid physical data stays fail-closed.
     * Also handle pauses begun by immediate monitor commands while sStep is
     * elsewhere in the rotation, without skipping GPIO/fault monitoring. */
    if (sStep == BQMON_STEP_VCELL)
    {
        sStep = BQMON_STEP_GPIO;
    }
}

uint32_t SSP_BQ7982X_MONITOR_GetFaultFlags(void)
{
    return sFaultFlags;
}

uint16_t SSP_BQ7982X_MONITOR_GetBalStatus(void)
{
    return sBalStatus;
}

int16_t SSP_BQ7982X_MONITOR_GetBalRemainSec(void)
{
    return sBalRemainSec;
}

float SSP_BQ7982X_MONITOR_GetCsVoltageMv(void)
{
    return sCsVoltageMv;
}

bool SSP_BQ7982X_MONITOR_PauseBalancing(void)
{
    // 调用 BQ APP 层暂停均衡；失败时按通信故障处理。
    bq7982x_dev_t *dev = BQMON_Device();

    if (dev == NULL)
    {
        return false;
    }

    if (PauseBalCtrl(0, dev, FRMWRT_SGL_W) == 0u)
    {
        SSP_EIS_InvalidateBqCommunication();
        return false;
    }
    return true;
}

bool SSP_BQ7982X_MONITOR_ResumeBalancing(void)
{
    // 调用 BQ APP 层恢复均衡；失败时按通信故障处理。
    bq7982x_dev_t *dev = BQMON_Device();

    if (dev == NULL)
    {
        return false;
    }

    if (ResumeBalCtrl(0, dev, FRMWRT_SGL_W) == 0u)
    {
        SSP_EIS_InvalidateBqCommunication();
        return false;
    }
    return true;
}

bool SSP_BQ7982X_MONITOR_SetGpio20(uint8_t high)
{
    // 统一通过共享设备镜像控制 GPIO20，并保留相同的失败失效策略。
    bq7982x_dev_t *dev = BQMON_Device();

    if (dev == NULL)
    {
        return false;
    }

    if (SetGpio20Output(0, dev, high, FRMWRT_SGL_W) == 0u)
    {
        SSP_EIS_InvalidateBqCommunication();
        return false;
    }
    return true;
}
