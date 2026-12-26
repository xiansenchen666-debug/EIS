#include "SSP_MOS.h"

#include "MSP_GPIO.h"
#include "SSP_EIS.h"
#include "SSP_PROTECT.h"
#include "data_center.h"

/*
 * MOS 输出执行层
 * ==============
 * 本模块是唯一允许操作充/放电 MOS GPIO 的业务层。打开 MOS 必须同时满足：
 * BQ 在线、BQ/NTC1/电流/故障样本全部有效且新鲜、无 BQ 故障，
 * 并且 SSP_PROTECT 给出对应方向许可。任一条件失败即关断。
 */

static volatile bool sChargeMosOn;
static volatile bool sDischargeMosOn;
/* 操作者期望状态在保护关断期间保留；保护恢复后据此自动重开。 */
static volatile bool sChargeDesired;
static volatile bool sDischargeDesired;
/* 对外上报的 request 始终与 GPIO 实际状态一致。 */
static volatile bool sChargeRequested;
static volatile bool sDischargeRequested;
static volatile bool sWakeAutoEnablePending;

static bool SSP_MOS_SafetyInterlocksHealthy(void)
{
    // 这是充电和放电共用的总门禁，任何 BQ 链路不可信都返回 false。
    return SSP_EIS_IsBqReady() &&
           DataCenter_AreMosSafetyInputsValid() &&
           (gDataCenter.FeatDiag.flt == 0u);
}

static void SSP_MOS_SyncOutputStatus(void)
{
    /* 上报请求状态必须与 GPIO 实际读回一致；保护恢复所需的原目标状态
     * 由 sChargeDesired/sDischargeDesired 单独保存，不暴露给上位机。 */
    uint8_t status = 0u;

    sChargeRequested = sChargeMosOn;
    sDischargeRequested = sDischargeMosOn;

    if (sChargeMosOn)
    {
        status |= SSP_MOS_OUT_STAT_CHARGE_ON;
    }
    if (sDischargeMosOn)
    {
        status |= SSP_MOS_OUT_STAT_DISCHARGE_ON;
    }
    gDataCenter.FeatTotal.out_stat = status;
}

void SSP_MOS_ChgControl(uint8_t set)
{
    /* 关断请求可直接执行；打开请求必须在关中断的短临界区内重新判断
     * 全部许可，避免保护状态与 GPIO 打开动作之间发生竞争。 */
    bool on = (set != 0u);
    uint32_t primask = 1u;

    if (on)
    {
        primask = __get_PRIMASK();
        __disable_irq();
        on = SSP_MOS_ChargeJudge();
    }

    // PA12/MCU_CHG 与 PA10/EN_RECHG 均为 MOS 控制输出，高电平表示打开对应充电通路。
    MSP_GPIO_Write(eMSP_GPIO_MCU_CHG, on ? 1u : 0u);
    MSP_GPIO_Write(eMSP_GPIO_EN_RECHG, on ? 1u : 0u);
    sChargeMosOn = (MSP_GPIO_Read(eMSP_GPIO_MCU_CHG) != 0u) &&
                   (MSP_GPIO_Read(eMSP_GPIO_EN_RECHG) != 0u);
    SSP_MOS_SyncOutputStatus();

    if ((set != 0u) && (primask == 0u))
    {
        __enable_irq();
    }
}

void SSP_MOS_DsgControl(uint8_t set)
{
    // 放电打开同样必须在短临界区重新检查 BQ 数据和保护许可。
    bool on = (set != 0u);
    uint32_t primask = 1u;

    if (on)
    {
        primask = __get_PRIMASK();
        __disable_irq();
        on = SSP_MOS_DischargeJudge();
    }

    MSP_GPIO_Write(eMSP_GPIO_MCU_DSG, on ? 1u : 0u);
    sDischargeMosOn = (MSP_GPIO_Read(eMSP_GPIO_MCU_DSG) != 0u);
    SSP_MOS_SyncOutputStatus();

    if ((set != 0u) && (primask == 0u))
    {
        __enable_irq();
    }
}

bool SSP_MOS_ChargeJudge(void)
{
    // 先过公共安全门禁，再读取充电方向专用保护许可。
    if (!SSP_MOS_SafetyInterlocksHealthy())
    {
        return false;
    }
    return SSP_PROTECT_IsChargeAllowed();
}

bool SSP_MOS_DischargeJudge(void)
{
    // 先过公共安全门禁，再读取放电方向专用保护许可。
    if (!SSP_MOS_SafetyInterlocksHealthy())
    {
        return false;
    }
    return SSP_PROTECT_IsDischargeAllowed();
}

void SSP_MOS_Init(void)
{
    // 上电第一时间初始化并明确关断所有 MOS，随后仍保持 fail-closed。
    MSP_GPIO_Init(eMSP_GPIO_EN_RECHG); // PA10：再充电/充电通路使能输出，高电平有效。
    MSP_GPIO_Init(eMSP_GPIO_MCU_DSG);  // PA11：放电 MOS 控制输出，高电平打开，低电平关断。
    MSP_GPIO_Init(eMSP_GPIO_MCU_CHG);  // PA12：充电 MOS 控制输出，高电平打开，低电平关断。

    sChargeMosOn = false;
    sDischargeMosOn = false;
    sChargeDesired = false;
    sDischargeDesired = false;
    sChargeRequested = false;
    sDischargeRequested = false;
    sWakeAutoEnablePending = false;
    SSP_MOS_ChgControl(0u);
    SSP_MOS_DsgControl(0u);
    SSP_MOS_Process();
}

void SSP_MOS_SetChargeEnabled(bool enabled)
{
    /* An explicit command supersedes the one-shot wake policy. */
    sWakeAutoEnablePending = false;
    sChargeDesired = enabled;
    SSP_MOS_ChgControl(enabled ? 1u : 0u);
}

void SSP_MOS_SetDischargeEnabled(bool enabled)
{
    /* An explicit command supersedes the one-shot wake policy. */
    sWakeAutoEnablePending = false;
    sDischargeDesired = enabled;
    SSP_MOS_DsgControl(enabled ? 1u : 0u);
}

void SSP_MOS_ArmWakeAutoEnable(void)
{
    /*
     * Wake completion only means the AFE is online. Cell/current/NTC/fault
     * samples are populated by the following monitor cycles, so do not issue
     * an open command yet: an early judge would fail and synchronise the
     * request back to OFF.
     */
    sWakeAutoEnablePending = true;
}

void SSP_MOS_CancelWakeAutoEnable(void)
{
    /*
     * Starting EIS must preserve the current MOS state. In particular, a
     * delayed post-wake action must not open both paths after the measurement
     * has already started.
     */
    sWakeAutoEnablePending = false;
}

void SSP_MOS_EmergencyOffFromIsr(void)
{
    // SHORT_OC ISR 的最短关断路径，不等待主循环或保护延时。
    SSP_MOS_ChgControl(0u);
    SSP_MOS_DsgControl(0u);
}

void SSP_MOS_Process(void)
{
    /*
     * Apply the default wake policy exactly once, after every safety sample is
     * valid. Wake establishes ON as the desired state for both directions.
     * Each direction is judged independently: an active protection keeps its
     * corresponding MOS OFF, while the desired state is retained so that the
     * MOS is reopened automatically after the configured recovery condition.
     */
    if (sWakeAutoEnablePending &&
        !SSP_EIS_IsMeasuringExclusive() &&
        SSP_EIS_IsBqReady() &&
        DataCenter_AreMosSafetyInputsValid())
    {
        sWakeAutoEnablePending = false;
        sChargeDesired = true;
        sDischargeDesired = true;
    }

    /* 周期重新计算目标和许可。保护触发时实际输出关闭但 desired 不清零；
     * 保护释放并完成恢复延时后，Judge 重新为 true，MOS 自动打开。 */
    bool charge_allow = sChargeDesired && SSP_MOS_ChargeJudge();
    bool discharge_allow = sDischargeDesired && SSP_MOS_DischargeJudge();

    if (charge_allow != sChargeMosOn)
    {
        SSP_MOS_ChgControl(charge_allow ? 1u : 0u);
    }
    if (discharge_allow != sDischargeMosOn)
    {
        SSP_MOS_DsgControl(discharge_allow ? 1u : 0u);
    }
}

bool SSP_MOS_IsChargeOn(void)
{
    return sChargeMosOn;
}

bool SSP_MOS_IsDischargeOn(void)
{
    return sDischargeMosOn;
}
