#include "SSP_EIS.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "ProjectConfig.h"
#include "SSP_DR19_CONFIG.h"
#include "BSP_BQ7982X_APP.h"
#include "data_center.h"
#include "MSP_GPIO.h"
#include "MSP_SPI.h"
#include "MSP_UART.h"
#include "SSP_BALANCE.h"
#include "SSP_BQ7982X_MONITOR.h"
#include "SSP_MOS.h"
#include "SSP_PROTECT.h"
#include "SSP_LITHIUM_PLATING_SERVICE.h"

/*
 * BQ/EIS 业务总控链路
 * ===================
 * 本文件是 BQ7982X 的上层调度中心，主要调用关系为：
 *
 * CUD 0xB0 命令 -> 保存命令变量 -> SSP_EIS_CUD_CommandProcess -> Dispatch
 *   WAKE          -> 非阻塞唤醒状态机 -> AutoAddress/NVM/PLL/Digital Sync
 *   REFRESH_BMS   -> GetVCell/GetCurrent -> DataCenter -> CUD 集中寄存器
 *   START_*       -> 基线采样 -> 参数计算/配置 -> DFE 等待 -> SMART_FREEZE
 *                 -> DFT 等待 -> 读取电压/电流相量 -> 复阻抗计算 -> 输出结果
 *   SLEEP         -> 停止 EIS -> BQ GOTO_SLEEP -> 数据失效并关闭 AFE 接口
 *
 * EIS 期间本模块独占 BQ SPI，总循环会暂停普通 BQ 监控任务，避免两个模块
 * 同时访问 SPI2。通信、CRC、同步、超时或计算异常都会使 BQ 状态失效，
 * DataCenter 随即判定安全输入不可用，MOS 链路保持 fail-closed。ASCII 入口
 * 已退出调度，所有控制和上报统一使用 0x90 CUD 帧。
 */

#define SSP_EIS_SCAN_FREQ_COUNT              (sizeof(sEisScanFreqs) / sizeof(sEisScanFreqs[0]))
#define SSP_EIS_TEST_TIMES_PER_FREQ          1u
#define SSP_EIS_MIN_CELL_COUNT               6u
#define SSP_EIS_MIN_FREQ_HZ                  0.01f
#define SSP_EIS_MAX_FREQ_HZ                  3500.0f
#define SSP_EIS_MAX_CELL_MV                  6000.0f
#define SSP_EIS_UART_LINE_MAX                128u
#define SSP_EIS_ASCII_PENDING_TIMEOUT_MS     1000u
#define SSP_EIS_RESULT_POLL_INTERVAL_MS      500u
#define SSP_EIS_TIME_DOMAIN_SNAPSHOT_INTERVAL_MS 500u
#define SSP_EIS_TIME_DOMAIN_FIRST_DELAY_MS   20u
#define SSP_EIS_DFT_TIMEOUT_MARGIN_MS        10000u
#define SSP_EIS_TOTAL_TIMEOUT_MARGIN_MS      15000u
#define SSP_EIS_MIN_TOTAL_TIMEOUT_MS         30000u
#define SSP_EIS_MAX_TOTAL_TIMEOUT_MS         1800000u
#define SSP_EIS_DIGITAL_SYNC_INTERVAL_MS     10u
#define SSP_EIS_DIGITAL_SYNC_TIMEOUT_MS      1000u
#define SSP_EIS_AFE_POWER_SETTLE_MS           20u

static const float32_t sEisScanFreqs[] = {
    3500.0f, 3230.55f, 2087.29f, 1348.62f, 871.5f,
    563.0f, 363.75f, 235.0f, 151.75f, 98.0f,
    63.5f, 40.0f, 25.25f, 16.0f, 10.0f,
    6.25f, 4.0f, 2.5f, 1.5f, 1.0f,
    0.63f, 0.4f, 0.25f, 0.16f, 0.1f, 0.06f, 0.04f
};

typedef enum
{
    // BQ 唤醒采用非阻塞状态机，每个需要等待的硬件时序都拆成独立阶段。
    SSP_EIS_WAKE_IDLE = 0,
    SSP_EIS_WAKE_AFE_POWER_DELAY,
    SSP_EIS_WAKE_PING,
    SSP_EIS_WAKE_DELAY,
    SSP_EIS_WAKE_CMD,
    SSP_EIS_WAKE_CMD_DELAY,
    SSP_EIS_WAKE_AUTO_ADDRESS,
    SSP_EIS_WAKE_DISABLE_TIMEOUT,
    SSP_EIS_WAKE_CRYSTAL_START,
    SSP_EIS_WAKE_CRYSTAL_CTRL,
    SSP_EIS_WAKE_CRYSTAL_CTRL_DELAY,
    SSP_EIS_WAKE_CRYSTAL_DELAY,
    SSP_EIS_WAKE_SLEEP_PING,
    SSP_EIS_WAKE_SLEEP_DELAY,
    SSP_EIS_WAKE_SLEEP_CMD,
    SSP_EIS_WAKE_SLEEP_CMD_DELAY,
    SSP_EIS_WAKE_READ_STATUS,
    SSP_EIS_WAKE_NVM_CONFIG,
    SSP_EIS_WAKE_APPLY_CELL_COUNT,
    SSP_EIS_WAKE_VERIFY_CELL_COUNT,
    SSP_EIS_WAKE_PLL_SYNC,
    SSP_EIS_WAKE_DIGITAL_SYNC_START,
    SSP_EIS_WAKE_GPIO20,
    SSP_EIS_WAKE_SYNC_WAIT,
} tSSPEisWakeState_t;

typedef enum
{
    // 区分上电内部唤醒和用户 WAKE 命令，以决定是否向 UART 返回 ACK。
    SSP_EIS_WAKE_REQUEST_BOOT = 0,
    SSP_EIS_WAKE_REQUEST_COMMAND,
} tSSPEisWakeRequest_t;

typedef enum
{
    // ASCII 命令解析后的内部动作枚举，解析与具体业务执行相互分离。
    SSP_EIS_COMMAND_NONE = 0,
    SSP_EIS_COMMAND_START_SWEEP,
    SSP_EIS_COMMAND_START_SINGLE,
    SSP_EIS_COMMAND_STOP,
    SSP_EIS_COMMAND_WAKE,
    SSP_EIS_COMMAND_SLEEP,
    SSP_EIS_COMMAND_GET_STATUS,
    SSP_EIS_COMMAND_GET_MONITOR,
    SSP_EIS_COMMAND_GET_BMS,
    SSP_EIS_COMMAND_GET_VOLTAGE,
    SSP_EIS_COMMAND_GET_CURRENT,
    SSP_EIS_COMMAND_SET_CELLS,
    SSP_EIS_COMMAND_SET_FREQ,
    SSP_EIS_COMMAND_INVALID_CELLS,
    SSP_EIS_COMMAND_INVALID_FREQ,
} tSSPEisCommandAction_t;

typedef struct
{
    tSSPEisCommandAction_t action;
    float32_t frequency_hz;
    uint8_t cell_count;
} tSSPEisCommand_t;

// BQ 软件镜像、通信缓冲区和当前测量结果均由本模块统一持有。
static bq7982x_dev_t sBQDev[TOTALBOARDS];
static bq7982x_syssta_t sBQSta;
static uint8_t sAddrResponse[TOTALBOARDS];
static uint8_t sBQRxBuffer[(MAXBYTES + 6) * TOTALBOARDS + 64u];
static float32_t sResultPhase[ACTIVECHANNELS * TOTALBOARDS];
static float32_t sResultMagnitude[ACTIVECHANNELS * TOTALBOARDS];
static float32_t sResultVoltageMagnitude[ACTIVECHANNELS * TOTALBOARDS];
static float32_t sResultCurrentMagnitude[ACTIVECHANNELS * TOTALBOARDS];
/* Overlay replay data on the phase cache. No extra 96-point RAM allocation. */
static union {
    float32_t phase[SSP_EIS_SCAN_FREQ_COUNT][ACTIVECHANNELS * TOTALBOARDS];
    LP_Point replay[LP_REPLAY_POINTS];
} sScanShared;
#define sScanResultPhase sScanShared.phase
static float32_t sScanResultMagnitude[SSP_EIS_SCAN_FREQ_COUNT][ACTIVECHANNELS * TOTALBOARDS];
static float32_t sScanResultReal[SSP_EIS_SCAN_FREQ_COUNT][ACTIVECHANNELS * TOTALBOARDS];
static float32_t sScanResultImag[SSP_EIS_SCAN_FREQ_COUNT][ACTIVECHANNELS * TOTALBOARDS];
static bool sScanResultValid[SSP_EIS_SCAN_FREQ_COUNT];
static float32_t sScanActualHz[SSP_EIS_SCAN_FREQ_COUNT];
/* Host-driven default sweep shares the existing cache with native sweep.
 * A frequency reversal/repeat starts a new acquisition, preventing stale mix. */
static float32_t sHostScanLastHz = 0.0f;

// 测量状态、唤醒状态和总线独占相关标志。
static tSSPEisState_t sState = SSP_EIS_STATE_IDLE;
static tSSPEisWakeState_t sWakeState = SSP_EIS_WAKE_IDLE;
static tSSPEisWakeRequest_t sWakeRequest = SSP_EIS_WAKE_REQUEST_BOOT;
static bool sBqReady = false;
static bool sDigitalSyncStable = false;
static bool sSweepActive = false;
static bool sStartPending = false;
static uint8_t sCellCount = ACTIVECHANNELS;
static uint8_t sSweepResultCellCount = ACTIVECHANNELS;
static uint8_t sScanIndex = 0u;
static uint8_t sCurrentFreqTestCount = 0u;
static uint8_t sWakeIndex = 0u;
static uint32_t sWakeStartMs = 0u;
static uint32_t sDigitalSyncStartMs = 0u;
static uint32_t sLastDigitalSyncMs = 0u;
// 各阶段起始时刻及由 BQ 参数计算得到的动态超时。
static uint32_t sStageStartMs = 0u;
static uint32_t sMeasurementStartMs = 0u;
static uint32_t sDftStartMs = 0u;
static uint32_t sDftTimeoutMs = 0u;
static uint32_t sTotalTimeoutMs = 0u;
static uint32_t sLastTimeDomainSnapshotMs = 0u;
static bool sTimeDomainSnapshotPending = false;
static float32_t sSingleFreqHz = 50.0f;
static bool sDiscardLongLine = false;
static bool sAsciiPending = false;
static uint16_t sAsciiObservedLength = 0u;
static uint32_t sAsciiLastProgressMs = 0u;

/* CUD 对外寄存器镜像。协议层只读写这些 RAM 变量，BQ/SPI 业务仍由
 * SSP_EIS 周期服务串行执行，避免在 UART 协议 Hook 内做耗时操作。 */
volatile uint8_t gSSP_EIS_CudCommand;
tSSPEisCudConfig_t gSSP_EIS_CudConfig;
tSSPEisCudStatus_t gSSP_EIS_CudStatus;
tSSPEisCudMonitor_t gSSP_EIS_CudMonitor;
tSSPEisCudImpedance_t gSSP_EIS_CudImpedance;
tSSPEisCudExcitation_t gSSP_EIS_CudExcitation;
volatile uint8_t gSSP_EIS_CudSweepSelector;
tSSPEisCudImpedance_t gSSP_EIS_CudSweepWindow;
tSSPEisCudDiagnostic_t gSSP_EIS_CudDiagnostic;
tSSPEisCellDisplay_t gSSP_EIS_CellDisplay;

static volatile bool sCudCommandPending;
static volatile uint8_t sCudPendingCommand;
static uint32_t sCudResultSequence;
/* 低功耗计时状态。DR19_LOW_POWER_ENABLE=0 时只初始化，不会驱动硬件。 */
static uint32_t sLowPowerLastActivityMs;
static uint32_t sSevereUvStartMs;
static bool sSevereUvTiming;

static void SSP_EIS_FailWake(void);

void SSP_EIS_InvalidateBqCommunication(void)
{
    /* BQ 通信一旦失败，立即同时撤销“在线”和“同步稳定”标志，并使
     * 电芯、故障、电流三类安全样本失效；CAP_SW 关闭以停止 EIS 激励。 */
    gSSP_EIS_CellDisplay.valid_mask = 0u;
    gSSP_EIS_CellDisplay.sampled_mask = 0u;
    sBqReady = false;
    sDigitalSyncStable = false;
    DataCenter_InvalidateCellSample();
    DataCenter_InvalidateBqFaultSample();
    DataCenter_InvalidateBqCurrentSample();
    DataCenter_InvalidateBqCellTempSample();
    sBQDev[0].GPIOTemp[BQ7982X_NTC_GPIO_NUMBER - 1u] = -999.0f;
    sLastTimeDomainSnapshotMs = 0u;
    sTimeDomainSnapshotPending = false;
    MSP_GPIO_Write(eMSP_GPIO_CAP_SW, 0u);
}

static bool SSP_EIS_WaitElapsed(uint32_t start_ms, uint32_t wait_ms)
{
    return ((uint32_t)(sys_gettick() - start_ms) >= wait_ms);
}

static void SSP_EIS_SendText(const char *text)
{
    /* 旧业务分支保留该调用以减少状态机改动，但 ASCII 通道已经关闭。 */
    (void)text;
}

static void SSP_EIS_SendFormat(const char *format, ...)
{
    /* 不再格式化字符串，避免 CUD 模式下浪费 MCU 栈和 CPU。 */
    (void)format;
}

static uint8_t SSP_EIS_ClampCellCount(uint8_t count)
{
    // 上位机请求值限制在产品最小值和编译期 ACTIVECHANNELS 之间。
    if (count < SSP_EIS_MIN_CELL_COUNT)
    {
        return SSP_EIS_MIN_CELL_COUNT;
    }
    if (count > ACTIVECHANNELS)
    {
        return ACTIVECHANNELS;
    }
    return count;
}

static uint16_t SSP_EIS_ResultCount(void)
{
    return (uint16_t)sCellCount * (uint16_t)TOTALBOARDS;
}

static uint16_t SSP_EIS_StorageIndex(uint16_t logical_index)
{
    // 将“连续逻辑通道号”映射到按 ACTIVECHANNELS 固定步长保存的内部数组。
    uint16_t board = logical_index / (uint16_t)sCellCount;
    uint16_t cell = logical_index % (uint16_t)sCellCount;
    return (uint16_t)(board * (uint16_t)ACTIVECHANNELS + cell);
}

static uint8_t SSP_EIS_RunStateCode(void)
{
    switch (sState)
    {
        case SSP_EIS_STATE_DFE_WAIT:
            return 1u;
        case SSP_EIS_STATE_DFT_WAIT:
            return 2u;
        case SSP_EIS_STATE_READ_WAIT:
            return 3u;
        case SSP_EIS_STATE_DONE:
            return 4u;
        default:
            return 0u;
    }
}

static bool SSP_EIS_FrequencyDomainActive(void)
{
    /* 这三个状态由 EIS 主状态机独占 BQ 总线；主状态机可在等待空档
 * 低速只读 VCELL、CURRENT1 和 AFE GPIO19 普通结果寄存器。 */
    return (sState == SSP_EIS_STATE_DFE_WAIT) ||
           (sState == SSP_EIS_STATE_DFT_WAIT) ||
           (sState == SSP_EIS_STATE_READ_WAIT);
}

static bool SSP_EIS_OperationalBusy(void)
{
    // 唤醒、待启动或 DFE/DFT 测量任一进行中都视为占用 BQ SPI。
    return sStartPending || sSweepActive ||
           (sWakeState != SSP_EIS_WAKE_IDLE) ||
           SSP_EIS_FrequencyDomainActive();
}

static uint32_t SSP_EIS_FrequencyToMilliHz(float32_t frequency_hz)
{
    if (!isfinite(frequency_hz) || (frequency_hz <= 0.0f))
    {
        return 0u;
    }
    return (uint32_t)lroundf(frequency_hz * 1000.0f);
}

static uint8_t SSP_EIS_CUD_ErrorFromReason(const char *reason)
{
    if (reason == NULL) return SSP_EIS_CUD_ERROR_NONE;
    if (strcmp(reason, "BASELINE_DATA") == 0) return SSP_EIS_CUD_ERROR_BASELINE_DATA;
    if (strcmp(reason, "BASELINE_READ") == 0) return SSP_EIS_CUD_ERROR_BASELINE_READ;
    if (strcmp(reason, "CONFIG") == 0) return SSP_EIS_CUD_ERROR_CONFIG;
    if (strcmp(reason, "STATUS_READ") == 0) return SSP_EIS_CUD_ERROR_STATUS_READ;
    if (strcmp(reason, "RESULT_READ") == 0) return SSP_EIS_CUD_ERROR_RESULT_READ;
    if (strcmp(reason, "ZERO_CURRENT") == 0) return SSP_EIS_CUD_ERROR_ZERO_CURRENT;
    if (strcmp(reason, "STOP") == 0) return SSP_EIS_CUD_ERROR_STOP;
    if (strcmp(reason, "MONITOR_ADC") == 0) return SSP_EIS_CUD_ERROR_MONITOR_ADC;
    if (strcmp(reason, "TOTAL_TIMEOUT") == 0) return SSP_EIS_CUD_ERROR_TOTAL_TIMEOUT;
    if (strcmp(reason, "DFT_TIMEOUT") == 0) return SSP_EIS_CUD_ERROR_DFT_TIMEOUT;
    if (strcmp(reason, "SMART_FREEZE") == 0) return SSP_EIS_CUD_ERROR_SMART_FREEZE;
    if (strcmp(reason, "DIGITAL_SYNC") == 0) return SSP_EIS_CUD_ERROR_DIGITAL_SYNC;
    return SSP_EIS_CUD_ERROR_CONFIG;
}

void SSP_EIS_CUD_RefreshSnapshot(void)
{
    float32_t active_frequency_hz = sSingleFreqHz;

    if (sSweepActive && (sScanIndex < SSP_EIS_SCAN_FREQ_COUNT))
    {
        active_frequency_hz = sEisScanFreqs[sScanIndex];
    }

    gSSP_EIS_CudStatus.eis_state = (uint8_t)sState;
    gSSP_EIS_CudStatus.run_state = SSP_EIS_RunStateCode();
    gSSP_EIS_CudStatus.wake_active =
        (sWakeState != SSP_EIS_WAKE_IDLE) ? 1u : 0u;
    gSSP_EIS_CudStatus.bq_ready = sBqReady ? 1u : 0u;
    gSSP_EIS_CudStatus.digital_sync_stable =
        sDigitalSyncStable ? 1u : 0u;
    gSSP_EIS_CudStatus.sweep_active = sSweepActive ? 1u : 0u;
    gSSP_EIS_CudStatus.busy = SSP_EIS_OperationalBusy() ? 1u : 0u;
    gSSP_EIS_CudStatus.cell_count = sCellCount;
    gSSP_EIS_CudStatus.active_sweep_index = sScanIndex;
    gSSP_EIS_CudStatus.sweep_point_count = (uint8_t)SSP_EIS_SCAN_FREQ_COUNT;
    gSSP_EIS_CudStatus.latest_result_valid =
        (gSSP_EIS_CudImpedance.valid_cell_mask != 0u) ? 1u : 0u;
    gSSP_EIS_CudStatus.charge_allowed =
        SSP_PROTECT_IsChargeAllowed() ? 1u : 0u;
    gSSP_EIS_CudStatus.discharge_allowed =
        SSP_PROTECT_IsDischargeAllowed() ? 1u : 0u;
    gSSP_EIS_CudStatus.charge_mos_on = SSP_MOS_IsChargeOn() ? 1u : 0u;
    gSSP_EIS_CudStatus.discharge_mos_on = SSP_MOS_IsDischargeOn() ? 1u : 0u;
    // 协议兼容字段保留，但请求值严格镜像当前MOS实际状态。
    gSSP_EIS_CudStatus.charge_mos_requested =
        gSSP_EIS_CudStatus.charge_mos_on;
    gSSP_EIS_CudStatus.discharge_mos_requested =
        gSSP_EIS_CudStatus.discharge_mos_on;
    gSSP_EIS_CudStatus.configured_frequency_millihz =
        SSP_EIS_FrequencyToMilliHz(sSingleFreqHz);
    gSSP_EIS_CudStatus.active_frequency_millihz =
        SSP_EIS_FrequencyToMilliHz(active_frequency_hz);
    gSSP_EIS_CudStatus.result_sequence = sCudResultSequence;
    gSSP_EIS_CudStatus.tick_ms = sys_gettick();
    gSSP_EIS_CudStatus.protect_flags = SSP_PROTECT_GetFlags();
    gSSP_EIS_CudStatus.safety_faults = gDataCenter.FeatDiag.prt_B;
    gSSP_EIS_CudStatus.bq_faults = gDataCenter.FeatDiag.flt;

    gSSP_EIS_CudMonitor.tick_ms = sys_gettick();
    gSSP_EIS_CudMonitor.current_ma = gDataCenter.Sample.current;
    gSSP_EIS_CudMonitor.sense_voltage_uv =
        (int32_t)lroundf(sBQDev[0].CSVoltage * 1000.0f);
    gSSP_EIS_CudMonitor.current_raw24 = sBQDev[0].CSVoltageRaw & 0x00FFFFFFu;
    gSSP_EIS_CudMonitor.afe_gpio19_ratio_milli_pct =
        (int32_t)lroundf(
            sBQDev[0].GPIOxVoltage[BQ7982X_NTC_GPIO_NUMBER - 1u] * 1000.0f);
    gSSP_EIS_CudMonitor.afe_gpio19_temp_millic =
        (int32_t)lroundf(
            sBQDev[0].GPIOTemp[BQ7982X_NTC_GPIO_NUMBER - 1u] * 1000.0f);
    gSSP_EIS_CudMonitor.pb1_current_raw12 =
        DataCenter_GetPb1CurrentRaw();
    gSSP_EIS_CudMonitor.pb1_current_voltage_uv =
        DataCenter_GetPb1CurrentVoltageUv();
    gSSP_EIS_CudMonitor.pb1_current_ma =
        DataCenter_GetPb1CurrentMa();
    gSSP_EIS_CudMonitor.cell_sample_valid =
        DataCenter_IsCellSampleFresh() ? 1u : 0u;
    gSSP_EIS_CudMonitor.current_sample_valid =
        DataCenter_IsCurrentSampleFreshValid() ? 1u : 0u;
    gSSP_EIS_CudMonitor.ntc_valid_mask = DataCenter_GetFreshNtcMask();
    gSSP_EIS_CudMonitor.ntc_sample_valid = ((gSSP_EIS_CudMonitor.ntc_valid_mask & 1u) != 0u);
    gSSP_EIS_CudMonitor.ntc1_c = gDataCenter.Sample.cell_temp[0];
    gSSP_EIS_CudMonitor.ntc2_c = gDataCenter.FeatTemp.t_mos;
    gSSP_EIS_CudMonitor.afe_gpio19_temp_valid =
        (sBqReady && DataCenter_IsBqCellTempSampleFreshValid()) ?
        1u : 0u;
    gSSP_EIS_CudMonitor.pb1_current_valid =
        DataCenter_IsPb1CurrentSampleFreshValid() ? 1u : 0u;
    gSSP_EIS_CudMonitor.fault_summary = sBQDev[0].FaultSummary.reg;
    gSSP_EIS_CudMonitor.fault_mem = sBQDev[0].FaultOtp.reg;
    memcpy(gSSP_EIS_CudMonitor.fault_sys,
           sBQDev[0].FaultSys,
           sizeof(gSSP_EIS_CudMonitor.fault_sys));
}

void SSP_EIS_CUD_RefreshSweepWindow(void)
{
    uint8_t frequency_index = gSSP_EIS_CudSweepSelector;
    uint16_t logical_index;

    memset(&gSSP_EIS_CudSweepWindow, 0, sizeof(gSSP_EIS_CudSweepWindow));
    if ((frequency_index >= SSP_EIS_SCAN_FREQ_COUNT) ||
        !sScanResultValid[frequency_index])
    {
        return;
    }

    gSSP_EIS_CudSweepWindow.result_sequence = sCudResultSequence;
    gSSP_EIS_CudSweepWindow.frequency_millihz =
        SSP_EIS_FrequencyToMilliHz(sScanResultValid[frequency_index] ?
            sScanActualHz[frequency_index] : sEisScanFreqs[frequency_index]);
    gSSP_EIS_CudSweepWindow.cell_count = sSweepResultCellCount;

    for (logical_index = 0u;
         (logical_index < sSweepResultCellCount) &&
         (logical_index < ACTIVECHANNELS);
         logical_index++)
    {
        uint16_t storage_index = logical_index;
        gSSP_EIS_CudSweepWindow.real[logical_index] =
            sScanResultReal[frequency_index][storage_index];
        gSSP_EIS_CudSweepWindow.imag[logical_index] =
            sScanResultImag[frequency_index][storage_index];
        gSSP_EIS_CudSweepWindow.magnitude[logical_index] =
            sScanResultMagnitude[frequency_index][storage_index];
        gSSP_EIS_CudSweepWindow.phase_deg[logical_index] =
            sScanResultPhase[frequency_index][storage_index];
        gSSP_EIS_CudSweepWindow.valid_cell_mask |=
            (uint16_t)(1u << logical_index);
    }
}

static uint32_t SSP_EIS_SecondsToMs(float32_t seconds)
{
    float32_t milliseconds;

    if (seconds <= 0.0f)
    {
        return 0u;
    }

    milliseconds = seconds * 1000.0f;
    if (milliseconds >= (float32_t)SSP_EIS_MAX_TOTAL_TIMEOUT_MS)
    {
        return SSP_EIS_MAX_TOTAL_TIMEOUT_MS;
    }
    return (uint32_t)(milliseconds + 0.5f);
}

static void SSP_EIS_ResetTiming(void)
{
    sStageStartMs = 0u;
    sMeasurementStartMs = 0u;
    sDftStartMs = 0u;
    sDftTimeoutMs = 0u;
    sTotalTimeoutMs = 0u;
    sTimeDomainSnapshotPending = false;
}

static void SSP_EIS_ArmTiming(void)
{
    /* EIS_Para_Calculation 产生秒单位的 DFE/DFT 等待时间；这里转换成
     * 调度器毫秒时间，并增加诊断余量，同时设置总超时和 DFT 分段超时。 */
    uint32_t dfe_wait_ms = SSP_EIS_SecondsToMs(sBQDev[0].dfe_wait_time);
    uint32_t dft_wait_ms = SSP_EIS_SecondsToMs(sBQDev[0].dft_wait_time);
    uint32_t total_timeout = dfe_wait_ms + dft_wait_ms;
    uint32_t now = sys_gettick();

    if (total_timeout >
        (SSP_EIS_MAX_TOTAL_TIMEOUT_MS - SSP_EIS_TOTAL_TIMEOUT_MARGIN_MS))
    {
        total_timeout = SSP_EIS_MAX_TOTAL_TIMEOUT_MS;
    }
    else
    {
        total_timeout += SSP_EIS_TOTAL_TIMEOUT_MARGIN_MS;
    }
    if (total_timeout < SSP_EIS_MIN_TOTAL_TIMEOUT_MS)
    {
        total_timeout = SSP_EIS_MIN_TOTAL_TIMEOUT_MS;
    }

    sStageStartMs = now;
    sMeasurementStartMs = now;
    /* EIS 启动后的第一个空闲调度轮次抓取一次同期低速时域快照。 */
    sLastTimeDomainSnapshotMs = now;
    sTimeDomainSnapshotPending = true;
    sDftStartMs = 0u;
    sDftTimeoutMs =
        (dft_wait_ms >
         (SSP_EIS_MAX_TOTAL_TIMEOUT_MS - SSP_EIS_DFT_TIMEOUT_MARGIN_MS)) ?
        SSP_EIS_MAX_TOTAL_TIMEOUT_MS :
        (dft_wait_ms + SSP_EIS_DFT_TIMEOUT_MARGIN_MS);
    sTotalTimeoutMs = total_timeout;
}

static void SSP_EIS_ReportStatus(void)
{
    // 向上位机报告电芯数、BQ 在线状态、测量阶段、同步状态和单频设置。
    SSP_EIS_SendFormat(
        "EIS_STATUS,%u,%u,%u,%u,%u,%u,%.6f\r\n",
        (unsigned)sCellCount,
        (unsigned)ACTIVECHANNELS,
        sBqReady ? 1u : 0u,
        (unsigned)SSP_EIS_RunStateCode(),
        sDigitalSyncStable ? 1u : 0u,
        sSweepActive ? 1u : 0u,
        (double)sSingleFreqHz);
}

static void SSP_EIS_EmitPoint(
    float32_t frequency_hz, uint8_t test_index, uint16_t logical_index)
{
    /* 将一个电芯的结果写入 CUD 0xB4/0xB5 快照。阻抗单位 Ω，电压单位 V，
     * 电流单位 A；2 mΩ 分流电阻已经在 MCU 内换算，上位机不得再次换算。 */
    uint16_t storage_index = SSP_EIS_StorageIndex(logical_index);
    uint16_t board = storage_index / (uint16_t)ACTIVECHANNELS;
    uint16_t cell = storage_index % (uint16_t)ACTIVECHANNELS;

    if (logical_index == 0u)
    {
        memset(&gSSP_EIS_CudImpedance, 0, sizeof(gSSP_EIS_CudImpedance));
        memset(&gSSP_EIS_CudExcitation, 0, sizeof(gSSP_EIS_CudExcitation));
        sCudResultSequence++;
        gSSP_EIS_CudImpedance.result_sequence = sCudResultSequence;
        gSSP_EIS_CudImpedance.frequency_millihz =
            SSP_EIS_FrequencyToMilliHz(frequency_hz);
        gSSP_EIS_CudImpedance.cell_count = sCellCount;
        gSSP_EIS_CudImpedance.test_index = test_index;
        gSSP_EIS_CudExcitation.result_sequence = sCudResultSequence;
        gSSP_EIS_CudExcitation.frequency_millihz =
            SSP_EIS_FrequencyToMilliHz(frequency_hz);
        gSSP_EIS_CudExcitation.cell_count = sCellCount;
        gSSP_EIS_CudExcitation.current_real_a =
            sBQDev[board].CSeis_R_Decode[0] /
            (1000.0f * BQ7982X_CURRENT_SHUNT_OHM);
        gSSP_EIS_CudExcitation.current_imag_a =
            sBQDev[board].CSeis_I_Decode[0] /
            (1000.0f * BQ7982X_CURRENT_SHUNT_OHM);
    }

    if (logical_index < ACTIVECHANNELS)
    {
        gSSP_EIS_CudImpedance.real[logical_index] =
            sBQDev[board].Zeis_R_Decode[cell];
        gSSP_EIS_CudImpedance.imag[logical_index] =
            sBQDev[board].Zeis_I_Decode[cell];
        gSSP_EIS_CudImpedance.magnitude[logical_index] =
            sResultMagnitude[storage_index];
        gSSP_EIS_CudImpedance.phase_deg[logical_index] =
            sResultPhase[storage_index];
        gSSP_EIS_CudImpedance.valid_cell_mask |=
            (uint16_t)(1u << logical_index);

        gSSP_EIS_CudExcitation.voltage_real_v[logical_index] =
            sBQDev[board].VCeis_R_Decode[cell] * 0.001f;
        gSSP_EIS_CudExcitation.voltage_imag_v[logical_index] =
            sBQDev[board].VCeis_I_Decode[cell] * 0.001f;
        gSSP_EIS_CudExcitation.voltage_magnitude_v[logical_index] =
            sResultVoltageMagnitude[storage_index];
        gSSP_EIS_CudExcitation.current_magnitude_a[logical_index] =
            sResultCurrentMagnitude[storage_index];
        gSSP_EIS_CudExcitation.valid_cell_mask |=
            (uint16_t)(1u << logical_index);
    }
}

void SSP_EIS_RefreshCellDisplay(void)
{
    gSSP_EIS_CellDisplay.version = 1u;
    gSSP_EIS_CellDisplay.age_ms = sys_gettick() - gSSP_EIS_CellDisplay.sample_tick_ms;
    if (!sBqReady || (gSSP_EIS_CellDisplay.age_ms > DR19_CELL_SAMPLE_MAX_AGE_MS))
    {
        gSSP_EIS_CellDisplay.valid_mask = 0u;
        gSSP_EIS_CellDisplay.sampled_mask = 0u;
    }
}

static void SSP_EIS_UpdateCellDisplay(void)
{
    uint8_t i;
    uint8_t count = sCellCount;
    if (count > 13u) count = 13u;
    if (count > ACTIVECHANNELS) count = ACTIVECHANNELS;
    gSSP_EIS_CellDisplay.version = 1u;
    gSSP_EIS_CellDisplay.cell_count = count;
    gSSP_EIS_CellDisplay.valid_mask = 0u;
    gSSP_EIS_CellDisplay.sampled_mask = 0u;
    gSSP_EIS_CellDisplay.seen_mask &= (uint16_t)((1u << count) - 1u);
    gSSP_EIS_CellDisplay.sample_tick_ms = sys_gettick();
    gSSP_EIS_CellDisplay.age_ms = 0u;
    for (i = 0u; i < count; i++)
    {
        float32_t mv = sBQDev[0].Vcellx[i] * 1000.0f;
        /* BQ returns unsigned ADC codes. Publish every representable reading,
         * including zero and out-of-range voltages, for display only. */
        if (isfinite(mv) && (mv >= 0.0f) && (mv <= 65535.0f))
        {
            gSSP_EIS_CellDisplay.cell_mv[i] = (uint16_t)(mv + 0.5f);
            gSSP_EIS_CellDisplay.sampled_mask |= (uint16_t)(1u << i);
            if ((mv >= 0.5f) && (mv <= SSP_EIS_MAX_CELL_MV))
                gSSP_EIS_CellDisplay.valid_mask |= (uint16_t)(1u << i);
            gSSP_EIS_CellDisplay.seen_mask |= (uint16_t)(1u << i);
        }
    }
}

static tSSPEisBqReadResult_t SSP_EIS_ReadVoltageWithPolicy(
    bool strict_failure)
{
    /* 调用 BQ APP 层读取电芯电压，检查有限值和 0～6 V 合理范围，
     * 再一次性提交到 DataCenter。严格读取失败会撤销样本和通信状态；
     * EIS 辅助快照失败则保留上一份完整样本，由 freshness 超时兜底。 */
    uint8_t i;
    uint8_t copy_count;
    int8_t prepared;
    uint16_t cell_mv[DC_MAX_CELL_NUM];

    if (!sBqReady)
    {
        return SSP_EIS_BQ_READ_IO_ERROR;
    }
    /* Every publisher, including immediate monitor commands and the EIS
     * baseline, must use a quiet sample. Balance-on readings stay exclusively
     * in SSP_BALANCE diagnostics and never reach the control inputs. */
    prepared = SSP_BALANCE_PrepareVoltageSample();
    if (prepared == 0)
    {
        return SSP_EIS_BQ_READ_BUSY;
    }
    if (prepared < 0)
    {
        gSSP_EIS_CellDisplay.valid_mask = 0u;
        gSSP_EIS_CellDisplay.sampled_mask = 0u;
        if (strict_failure)
        {
            DataCenter_InvalidateCellSample();
            SSP_EIS_InvalidateBqCommunication();
        }
        return SSP_EIS_BQ_READ_IO_ERROR;
    }
    if (GetVCell(0, &sBQDev[0], sBQRxBuffer, FRMWRT_SGL_R) != 0u)
    {
        gSSP_EIS_CellDisplay.valid_mask = 0u;
        gSSP_EIS_CellDisplay.sampled_mask = 0u;
        if (strict_failure)
        {
            DataCenter_InvalidateCellSample();
            SSP_EIS_InvalidateBqCommunication();
        }
        SSP_BALANCE_FinishVoltageSample(false);
        return SSP_EIS_BQ_READ_IO_ERROR;
    }

    /* Publish independent channel diagnostics before the all-or-nothing safety gate. */
    SSP_EIS_UpdateCellDisplay();
    copy_count = sCellCount;
    if (copy_count > ACTIVECHANNELS)
    {
        copy_count = ACTIVECHANNELS;
    }
    if (copy_count > DC_MAX_CELL_NUM)
    {
        copy_count = DC_MAX_CELL_NUM;
    }

    for (i = 0u; i < copy_count; i++)
    {
        float32_t millivolts = sBQDev[0].Vcellx[i] * 1000.0f;

        if (!isfinite(millivolts) || (millivolts <= 0.0f) ||
            (millivolts > SSP_EIS_MAX_CELL_MV))
        {
            if (strict_failure)
            {
                DataCenter_InvalidateCellSample();
            }
            SSP_BALANCE_FinishVoltageSample(false);
            return SSP_EIS_BQ_READ_DATA_INVALID;
        }
        cell_mv[i] = (uint16_t)(millivolts + 0.5f);
    }

    for (i = 0u; i < copy_count; i++)
    {
        gDataCenter.Sample.cell_volt[i] = cell_mv[i];
    }
    for (; i < DC_MAX_CELL_NUM; i++)
    {
        gDataCenter.Sample.cell_volt[i] = 0u;
    }
    if (!DataCenter_MarkCellSampleValid(copy_count))
    {
        SSP_BALANCE_FinishVoltageSample(false);
        return SSP_EIS_BQ_READ_DATA_INVALID;
    }
    SSP_BALANCE_FinishVoltageSample(true);
    return SSP_EIS_BQ_READ_OK;
}

static tSSPEisBqReadResult_t SSP_EIS_ReadVoltageInternal(void)
{
    return SSP_EIS_ReadVoltageWithPolicy(true);
}

static bool SSP_EIS_ReadCurrentWithPolicy(bool strict_failure)
{
    /* GetCurrent 先得到 CS 电压；DataCenter 再按 2 mΩ 换算 mA，并检查
     * 24 位 ADC 是否接近正负满量程。失败会使电流样本和 BQ 在线状态失效。 */
    if (!sBqReady)
    {
        if (strict_failure)
        {
            DataCenter_InvalidateBqCurrentSample();
        }
        return false;
    }

    if ((GetCurrent(0, &sBQDev[0], sBQRxBuffer, FRMWRT_SGL_R) != 0u) ||
        !isfinite(sBQDev[0].CSVoltage))
    {
        if (strict_failure)
        {
            DataCenter_InvalidateBqCurrentSample();
            SSP_EIS_InvalidateBqCommunication();
        }
        return false;
    }
    (void)DataCenter_UpdateBqCurrentSample(
        sBQDev[0].CSVoltageRaw, sBQDev[0].CSVoltage);
    return true;
}

static bool SSP_EIS_ReadCurrentInternal(void)
{
    return SSP_EIS_ReadCurrentWithPolicy(true);
}

static void SSP_EIS_CaptureTimeDomainSnapshot(uint32_t now)
{
    /* DFE/DFT 期间串行只读普通结果和故障寄存器，形成低速近同时快照。
     * 它们不是 DFE 的 7.812 kHz 原始样本，也不能替代 EIS_CS 相量。
     * 这里绝不写 ADC_GO、ADC_CTRL、MUX、LPF、DFE 或 DFT。 */
    sLastTimeDomainSnapshotMs = now;
    sTimeDomainSnapshotPending = false;

    /* 辅助 VCELL/CURRENT1/GPIO19 快照单次失败时保留上一份完整样本；若
     * 连续失败，DataCenter 会在各自 freshness 超时后禁止 MOS。这样既不
     * 会把 EIS 相位切换后结果寄存器尚未更新的瞬态误报成输入失效，也不
     * 掩盖持续通信/采样故障。主流程失败仍按通信故障立即处理。 */
    (void)SSP_EIS_ReadVoltageWithPolicy(false);
    (void)SSP_EIS_ReadCurrentWithPolicy(false);
    (void)BQ7982X_ReadGpio19NtcResultOnly(
        0u, &sBQDev[0], sBQRxBuffer, false);
    (void)SSP_BQ7982X_MONITOR_ReadFaultSnapshot(false);
}

static void SSP_EIS_ServiceTimeDomainSnapshot(uint32_t now)
{
    uint32_t elapsed_ms = (uint32_t)(now - sLastTimeDomainSnapshotMs);

    if (!SSP_EIS_FrequencyDomainActive())
    {
        return;
    }
    if (sTimeDomainSnapshotPending)
    {
        /* ADC_GO 会清零普通结果寄存器，先留出一次转换更新时间。 */
        if (elapsed_ms < SSP_EIS_TIME_DOMAIN_FIRST_DELAY_MS)
        {
            return;
        }
    }
    else if (elapsed_ms < SSP_EIS_TIME_DOMAIN_SNAPSHOT_INTERVAL_MS)
    {
        return;
    }

    SSP_EIS_CaptureTimeDomainSnapshot(now);
}

static void SSP_EIS_ReportCurrentData(const char *sample_kind)
{
    bool valid = DataCenter_IsCurrentSampleFreshValid();
    float32_t current_a = valid ?
        ((float32_t)gDataCenter.Sample.current / 1000.0f) : 0.0f;
    float32_t sense_mv = valid ? sBQDev[0].CSVoltage : 0.0f;

    /* BQ CURRENT1 time-domain result: kind,tick,current_A,sense_mV,raw24,valid. */
    SSP_EIS_SendFormat(
        "CURRENT_DATA,%s,%lu,%.6f,%.6f,0x%06lX,%u\r\n",
        sample_kind,
        (unsigned long)sys_gettick(),
        (double)current_a,
        (double)sense_mv,
        (unsigned long)sBQDev[0].CSVoltageRaw,
        valid ? 1u : 0u);
}

static void SSP_EIS_ReportAfeGpio19Data(const char *sample_kind)
{
    float ratio_pct;
    float temp_c;

    if (!sBqReady)
    {
        return;
    }
    ratio_pct = sBQDev[0].GPIOxVoltage[BQ7982X_NTC_GPIO_NUMBER - 1u];
    temp_c = sBQDev[0].GPIOTemp[BQ7982X_NTC_GPIO_NUMBER - 1u];
    SSP_EIS_SendFormat(
        "AFE_GPIO19_DATA,%s,%lu,%.3f,%.3f\r\n",
        sample_kind,
        (unsigned long)sys_gettick(),
        (double)ratio_pct,
        (double)temp_c);
}

static void SSP_EIS_ReportSafetyData(const char *sample_kind)
{
    uint32_t protect_flags = SSP_PROTECT_GetFlags();
    uint16_t safety_faults = gDataCenter.FeatDiag.prt_B;
    uint32_t bq_faults = gDataCenter.FeatDiag.flt;
    uint8_t output_status = gDataCenter.FeatTotal.out_stat;

    /*
     * Protection/MOS snapshot:
     * kind,tick,protection,safety-data,BQ-fault,charge-allowed,
     * discharge-allowed,charge-MOS,discharge-MOS,emergency,out-status.
     * MOS state comes from SSP_MOS GPIO readback, not from the allow request.
     */
    SSP_EIS_SendFormat(
        "SAFETY_DATA,%s,%lu,0x%08lX,0x%04X,0x%08lX,%u,%u,%u,%u,%u,0x%02X\r\n",
        sample_kind,
        (unsigned long)sys_gettick(),
        (unsigned long)protect_flags,
        (unsigned)safety_faults,
        (unsigned long)bq_faults,
        SSP_PROTECT_IsChargeAllowed() ? 1u : 0u,
        SSP_PROTECT_IsDischargeAllowed() ? 1u : 0u,
        SSP_MOS_IsChargeOn() ? 1u : 0u,
        SSP_MOS_IsDischargeOn() ? 1u : 0u,
        0u,
        (unsigned)output_status);
}

/*
 * BMS_DATA/BMS_CELL are the slow/DC samples used while excitation is off.
 * EIS_DATA is intentionally separate: it contains the complex AC result read
 * from the BQ79826 EIS result register bank while excitation is on.
 */
static void SSP_EIS_ReportBmsData(const char *sample_kind)
{
    uint8_t i;
    uint32_t tick_ms = sys_gettick();

    SSP_EIS_SendFormat(
        "BMS_DATA,%s,%lu,%ld,%ld,%d,%d,%u\r\n",
        sample_kind,
        (unsigned long)tick_ms,
        (long)gDataCenter.FeatVolt.v_sum,
        (long)gDataCenter.Sample.current,
        (int)gDataCenter.Sample.cell_temp[0],
        (int)gDataCenter.FeatTemp.t_mos,
        (unsigned)sCellCount);

    for (i = 0u; (i < sCellCount) && (i < DC_MAX_CELL_NUM); i++)
    {
        SSP_EIS_SendFormat(
            "BMS_CELL,%s,%lu,%u,%u\r\n",
            sample_kind,
            (unsigned long)tick_ms,
            (unsigned)(i + 1u),
            (unsigned)gDataCenter.Sample.cell_volt[i]);
    }
}

static void SSP_EIS_ReportMonitorData(bool voltage_valid, bool current_valid)
{
    uint8_t i;

    if (voltage_valid)
    {
        for (i = 0u; i < sCellCount; i++)
        {
            uint16_t raw =
                ((uint16_t)sBQDev[0].VcellSinglex[i * 2u] << 8) |
                (uint16_t)sBQDev[0].VcellSinglex[i * 2u + 1u];
            SSP_EIS_SendFormat(
                "VCELL,%u,%.6f,0x%04X\r\n",
                (unsigned)(i + 1u),
                (double)sBQDev[0].Vcellx[i],
                (unsigned)raw);
        }
    }

    if (current_valid)
    {
        SSP_EIS_ReportCurrentData("MONITOR");
    }
}

static void SSP_EIS_ReportDiagnostics(
    const char *reason, uint8_t failed_state, float32_t frequency_hz,
    uint32_t elapsed_ms, const bq7982x_eis_diag_t *diag, bool diag_valid)
{
    gSSP_EIS_CudDiagnostic.error_sequence++;
    gSSP_EIS_CudDiagnostic.elapsed_ms = elapsed_ms;
    gSSP_EIS_CudDiagnostic.frequency_millihz =
        SSP_EIS_FrequencyToMilliHz(frequency_hz);
    gSSP_EIS_CudDiagnostic.error_code =
        SSP_EIS_CUD_ErrorFromReason(reason);
    gSSP_EIS_CudDiagnostic.failed_state = failed_state;
    gSSP_EIS_CudDiagnostic.diagnostics_valid = diag_valid ? 1u : 0u;
    if (diag_valid && (diag != NULL))
    {
        gSSP_EIS_CudDiagnostic.eis_stat = diag->eis_stat;
        gSSP_EIS_CudDiagnostic.smart_freeze_stat1 =
            diag->smart_freeze_stat1;
        gSSP_EIS_CudDiagnostic.smart_freeze_stat2 =
            diag->smart_freeze_stat2;
        gSSP_EIS_CudDiagnostic.slot_count = diag->slot_count;
        gSSP_EIS_CudDiagnostic.dfe_ctrl26 = diag->dfe_ctrl26;
        gSSP_EIS_CudDiagnostic.dsr_offset = diag->dsr_offset;
        gSSP_EIS_CudDiagnostic.dsr_reg = diag->dsr_reg;
    }

    gSSP_EIS_CudStatus.command_status = SSP_EIS_CUD_CMD_STATUS_FAILED;
}

static bool SSP_EIS_StopHardware(void)
{
    // 只负责向 BQ 发送 EIS 停止命令，不改变软件状态或恢复监控 ADC。
    if (!sBqReady)
    {
        return true;
    }
    return (EIS_Stop(0, &sBQDev[0], FRMWRT_ALL_W) == 0);
}

static bool SSP_EIS_ClearLatchedEisFaults(void)
{
    if (!sBqReady)
    {
        return false;
    }
    return (WriteReg(0, BQ7982X_FAULT_RST3_OFFSET,
                     BQ7982X_MSK_FAULT_RST3_RST_SYS_EIS,
                     1, FRMWRT_ALL_W) >= 0);
}

static bool SSP_EIS_RestoreMonitorAdc(void)
{
    // EIS 停止后重新开启 VC/CS 连续转换，等待首个 CURRENT1 结果生成。
    if (!sBqReady ||
        (BQ7982X_StartMonitorAdc(
             0, &sBQDev[0], FRMWRT_ALL_W) != 0))
    {
        DataCenter_InvalidateBqCurrentSample();
        return false;
    }

    /* CURRENT1 is a conversion result, not the ADC control write-back. */
    Delay_ms(5u);
    return true;
}

static void SSP_EIS_ResetMeasurementState(tSSPEisState_t final_state)
{
    SSP_LP_Reset(LP_ABORTED, LP_REASON_INCOMPLETE);
    sHostScanLastHz = 0.0f;
    memset(sScanResultValid, 0, sizeof(sScanResultValid));
    // 统一清除扫频索引、待启动标志、超时计时和 CAP_SW 激励开关。
    sSweepActive = false;
    sStartPending = false;
    sScanIndex = 0u;
    sCurrentFreqTestCount = 0u;
    SSP_EIS_ResetTiming();
    MSP_GPIO_Write(eMSP_GPIO_CAP_SW, 0u);
    sState = final_state;
}

static void SSP_EIS_AbortMeasurement(const char *reason, bool with_diagnostics)
{
    /* 异常收口顺序：尝试停硬件 -> 清软件状态 -> 可选读取诊断寄存器 ->
     * 使所有 BQ 安全数据失效 -> 向上位机报告原因。 */
    bq7982x_eis_diag_t diag;
    uint8_t failed_state = SSP_EIS_RunStateCode();
    float32_t frequency_hz = sBQDev[0].eis_frequency;
    uint32_t elapsed_ms = (sMeasurementStartMs == 0u) ?
                          0u : (uint32_t)(sys_gettick() - sMeasurementStartMs);
    bool stop_ok = SSP_EIS_StopHardware();
    bool diag_valid = false;

    SSP_EIS_ResetMeasurementState(SSP_EIS_STATE_ERROR);
    if (with_diagnostics && stop_ok && sBqReady)
    {
        diag_valid =
            (EIS_ReadDiagnostics(0, &sBQDev[0], sBQRxBuffer, &diag) == 0);
    }
    SSP_EIS_InvalidateBqCommunication();

    SSP_EIS_ReportDiagnostics(
        reason, failed_state, frequency_hz, elapsed_ms,
        with_diagnostics ? &diag : NULL,
        with_diagnostics && diag_valid);

    if (!stop_ok)
    {
        SSP_EIS_SendText("ERR_EIS:STOP\r\n");
    }
}

static bool SSP_EIS_ConfigDfe(void)
{
    /* 为当前单频或扫频点计算 BQ 参数、写入 EIS 配置、接通 CAP_SW 并
     * 启动 PWM/DFE；成功后进入 DFE_WAIT，后续等待由周期状态机完成。 */
    float32_t frequency_hz;

    if (!sBqReady)
    {
        return false;
    }

    if (sSweepActive)
    {
        if (sScanIndex >= SSP_EIS_SCAN_FREQ_COUNT)
        {
            return false;
        }
        frequency_hz = sEisScanFreqs[sScanIndex];
    }
    else
    {
        frequency_hz = sSingleFreqHz;
    }

    if (!isfinite(frequency_hz) ||
        (frequency_hz < SSP_EIS_MIN_FREQ_HZ) ||
        (frequency_hz > SSP_EIS_MAX_FREQ_HZ))
    {
        return false;
    }

    EIS_Para_Calculation(0, &sBQDev[0], frequency_hz);
    if (EIS_Config(0, &sBQDev[0], sBQRxBuffer, FRMWRT_ALL_W) != 0)
    {
        return false;
    }

    MSP_GPIO_Write(eMSP_GPIO_CAP_SW, 1u);
    if (EIS_PWM(0, &sBQDev[0], FRMWRT_ALL_W) != 0)
    {
        MSP_GPIO_Write(eMSP_GPIO_CAP_SW, 0u);
        return false;
    }

    sState = SSP_EIS_STATE_DFE_WAIT;
    SSP_EIS_ArmTiming();
    return true;
}

static bool SSP_EIS_StartPendingMeasurement(void)
{
    /* 真正施加 EIS 激励前先抓取电芯电压基线。进入频域测量后，主状态机
 * 会在等待空档低速读取普通时域电压、电流和 AFE GPIO19 温度快照。 */
    tSSPEisBqReadResult_t voltage_result;

    if (!sStartPending || !sBqReady)
    {
        return false;
    }

    /* CAP_SW/PWM 打开前先更新电压基线；启动后由低速快照服务同期读取
 * VCELL、CURRENT1、AFE GPIO19 和故障寄存器，不把普通结果当作 EIS 相量。 */
    voltage_result = SSP_EIS_ReadVoltageInternal();
    if (voltage_result == SSP_EIS_BQ_READ_BUSY)
    {
        /* The request remains accepted while balance-off voltage settles.
         * Returning failure here contradicts sStartPending and makes the
         * host abandon a measurement that the next EIS tick will start. */
        return true;
    }
    if (voltage_result != SSP_EIS_BQ_READ_OK)
    {
        SSP_EIS_ResetMeasurementState(SSP_EIS_STATE_ERROR);
        SSP_EIS_ReportDiagnostics(
            (voltage_result == SSP_EIS_BQ_READ_DATA_INVALID) ?
                "BASELINE_DATA" : "BASELINE_READ",
            SSP_EIS_RunStateCode(), sSingleFreqHz, 0u, NULL, false);
        return false;
    }
    DataCenter_Process();
    SSP_EIS_ReportBmsData("BASELINE");
    SSP_EIS_ReportSafetyData("BASELINE");

    sStartPending = false;
    if (!SSP_EIS_ConfigDfe())
    {
        SSP_EIS_AbortMeasurement("CONFIG", true);
        return false;
    }
    return true;
}

static void SSP_EIS_ReadResult(void)
{
    /* 结果处理顺序：确认 DFT 完成 -> 读取 VC/CS 复数相量 -> 计算 Z=V/I
     * -> 停止 EIS -> 恢复监控 ADC -> 输出/缓存当前频点 -> 推进扫频索引。 */
    uint16_t logical_index;
    uint8_t cache_index;
    int8_t status = EISCompleteCheck(
        0, &sBQDev[0], sBQRxBuffer, FRMWRT_SGL_R);
    float32_t frequency_hz = sSweepActive ?
                             sEisScanFreqs[sScanIndex] : sSingleFreqHz;
    for (cache_index = 0u; cache_index < SSP_EIS_SCAN_FREQ_COUNT; cache_index++)
    {
        if (fabsf(frequency_hz - sEisScanFreqs[cache_index]) <
            sEisScanFreqs[cache_index] * 0.001f) break;
    }
    /* The default table uses 98 Hz. Preserve exact 100-Hz host measurements
     * in that slot and report their actual frequency to the classifier. */
    if (cache_index == SSP_EIS_SCAN_FREQ_COUNT &&
        fabsf(frequency_hz - 100.0f) < 0.001f)
    {
        for (cache_index = 0u; cache_index < SSP_EIS_SCAN_FREQ_COUNT; cache_index++)
            if (fabsf(sEisScanFreqs[cache_index] - 98.0f) < 0.001f) break;
    }

    if (status < 0)
    {
        SSP_EIS_AbortMeasurement("STATUS_READ", true);
        return;
    }
    if (status == 0)
    {
        sState = SSP_EIS_STATE_READ_WAIT;
        sStageStartMs = sys_gettick();
        return;
    }

    // 分别读取电压相量和 CS 分流电压相量的实部、虚部。
    if ((Read_EIS_CV(0, &sBQDev[0], sBQRxBuffer, FRMWRT_SGL_R) < 0) ||
        (Read_EIS_CC(0, &sBQDev[0], sBQRxBuffer, FRMWRT_SGL_R) < 0))
    {
        SSP_EIS_AbortMeasurement("RESULT_READ", true);
        return;
    }

    /* DFT 结果已经锁存且 EIS ADC 尚未关闭。此处强制抓取一次普通结果
     * 快照，保证持续时间短于 500 ms 的高频测量也能带回同期时域数据。 */
    SSP_EIS_CaptureTimeDomainSnapshot(sys_gettick());

    // 执行复数除法并换算为 Ω、V、A；电流为零或出现 NaN/Inf 时失败。
    if (EIS_Z_Cal(
            &sBQDev[0], sResultPhase, sResultMagnitude,
            sResultVoltageMagnitude, sResultCurrentMagnitude) < 0)
    {
        SSP_EIS_AbortMeasurement("ZERO_CURRENT", true);
        return;
    }

    // 读取成功后立即撤销激励，随后恢复普通监控 ADC。
    if (!SSP_EIS_StopHardware())
    {
        SSP_EIS_ResetMeasurementState(SSP_EIS_STATE_ERROR);
        SSP_EIS_InvalidateBqCommunication();
        SSP_EIS_ReportDiagnostics(
            "STOP", SSP_EIS_RunStateCode(), frequency_hz,
            0u, NULL, false);
        return;
    }
    MSP_GPIO_Write(eMSP_GPIO_CAP_SW, 0u);

    if (!SSP_EIS_ClearLatchedEisFaults())
    {
        SSP_EIS_ResetMeasurementState(SSP_EIS_STATE_ERROR);
        SSP_EIS_InvalidateBqCommunication();
        SSP_EIS_ReportDiagnostics(
            "STOP", SSP_EIS_RunStateCode(), frequency_hz,
            0u, NULL, false);
        return;
    }

    if (!SSP_EIS_RestoreMonitorAdc())
    {
        SSP_EIS_ResetMeasurementState(SSP_EIS_STATE_ERROR);
        SSP_EIS_InvalidateBqCommunication();
        SSP_EIS_ReportDiagnostics(
            "MONITOR_ADC", SSP_EIS_RunStateCode(), frequency_hz,
            0u, NULL, false);
        return;
    }

    /* 频域结果和普通时域快照分别保存：阻抗计算只使用 EIS VC/CS 相量，
     * CURRENT1 只更新 DataCenter 和上位机的低速时域显示。 */

    sState = SSP_EIS_STATE_DONE;
    SSP_EIS_ResetTiming();

    for (logical_index = 0u;
         logical_index < SSP_EIS_ResultCount();
         logical_index++)
    {
        uint16_t storage_index = SSP_EIS_StorageIndex(logical_index);
        uint16_t board = storage_index / (uint16_t)ACTIVECHANNELS;
        uint16_t cell = storage_index % (uint16_t)ACTIVECHANNELS;

        if (cache_index < SSP_EIS_SCAN_FREQ_COUNT)
        {
            sScanResultPhase[cache_index][storage_index] =
                sResultPhase[storage_index];
            sScanResultMagnitude[cache_index][storage_index] =
                sResultMagnitude[storage_index];
            sScanResultReal[cache_index][storage_index] =
                sBQDev[board].Zeis_R_Decode[cell];
            sScanResultImag[cache_index][storage_index] =
                sBQDev[board].Zeis_I_Decode[cell];
        }

        SSP_LP_RecordPoint((uint8_t)logical_index, frequency_hz,
                          sBQDev[board].Zeis_R_Decode[cell],
                          sBQDev[board].Zeis_I_Decode[cell]);
        SSP_EIS_EmitPoint(
            frequency_hz,
            (uint8_t)(sCurrentFreqTestCount + 1u),
            logical_index);
    }

    if (cache_index < SSP_EIS_SCAN_FREQ_COUNT)
    {
        sScanActualHz[cache_index] = frequency_hz;
        sScanResultValid[cache_index] = true;
    }
    if (!sSweepActive) {
        (void)SSP_LP_EndScan();
    }

    if (sSweepActive)
    {
        sCurrentFreqTestCount++;
        if (sCurrentFreqTestCount < SSP_EIS_TEST_TIMES_PER_FREQ)
        {
            sState = SSP_EIS_STATE_IDLE;
            if (!SSP_EIS_ConfigDfe())
            {
                SSP_EIS_AbortMeasurement("CONFIG", true);
            }
            return;
        }

        sCurrentFreqTestCount = 0u;
        sScanIndex++;
        if (sScanIndex < SSP_EIS_SCAN_FREQ_COUNT)
        {
            sState = SSP_EIS_STATE_IDLE;
            if (!SSP_EIS_ConfigDfe())
            {
                SSP_EIS_AbortMeasurement("CONFIG", true);
            }
            return;
        }

        sSweepActive = false;
        sScanIndex = 0u;
        (void)SSP_LP_EndScan();
    }

    if ((gSSP_EIS_CudStatus.last_command == SSP_EIS_CUD_CMD_START_SINGLE) ||
        (gSSP_EIS_CudStatus.last_command == SSP_EIS_CUD_CMD_START_SWEEP))
    {
        gSSP_EIS_CudStatus.command_status = SSP_EIS_CUD_CMD_STATUS_COMPLETED;
    }
    SSP_EIS_CUD_RefreshSnapshot();
}

static void SSP_EIS_MarkWakeWait(tSSPEisWakeState_t next_state)
{
    // 记录下一等待阶段和起始时刻，实现不阻塞主循环的硬件延时。
    sWakeState = next_state;
    sWakeStartMs = sys_gettick();
}

static void SSP_EIS_FinishWake(void)
{
    // 只有全部寻址、配置、同步步骤成功后，才正式置 sBqReady=true。
    tSSPEisWakeRequest_t request = sWakeRequest;

    /* Clearing the balance timer bank is best effort. A single failed
     * balancing write must not invalidate an otherwise completed BQ wake-up;
     * the normal balance task can retry it after the monitor is online. */
    (void)BQ7982X_StopCellBalancing(
        0u, &sBQDev[0], FRMWRT_SGL_W);
    SSP_BALANCE_Init();
    sBqReady = true;
    /*
     * Reopen the normal charge/discharge paths only after the post-wake
     * monitor has supplied a complete, fresh safety snapshot.
     */
    if (sStartPending || sSweepActive)
    {
        /* A measurement requested during wake keeps both MOS paths unchanged. */
        SSP_MOS_CancelWakeAutoEnable();
    }
    else
    {
        SSP_MOS_ArmWakeAutoEnable();
    }
    sWakeState = SSP_EIS_WAKE_IDLE;
    sWakeRequest = SSP_EIS_WAKE_REQUEST_BOOT;
    sState = SSP_EIS_STATE_IDLE;

    if (request == SSP_EIS_WAKE_REQUEST_COMMAND)
    {
        if (gSSP_EIS_CudStatus.last_command == SSP_EIS_CUD_CMD_WAKE)
        {
            gSSP_EIS_CudStatus.command_status =
                SSP_EIS_CUD_CMD_STATUS_COMPLETED;
        }
    }

    SSP_EIS_CUD_RefreshSnapshot();
    SSP_EIS_StartPendingMeasurement();
}

static void SSP_EIS_FailWake(void)
{
    // 任一阶段失败都撤销 BQ 有效状态、停止待测任务并关闭 AFE 供电接口。
    tSSPEisWakeRequest_t request = sWakeRequest;
    tSSPEisWakeState_t failed_wake_state = sWakeState;

    SSP_EIS_InvalidateBqCommunication();
    sWakeState = SSP_EIS_WAKE_IDLE;
    sWakeRequest = SSP_EIS_WAKE_REQUEST_BOOT;
    sStartPending = false;
    sSweepActive = false;
    sState = SSP_EIS_STATE_ERROR;
    MSP_GPIO_Write(eMSP_GPIO_AFE_TSON, 1u);

    if (request == SSP_EIS_WAKE_REQUEST_COMMAND)
    {
        gSSP_EIS_CudDiagnostic.error_sequence++;
        gSSP_EIS_CudDiagnostic.error_code = SSP_EIS_CUD_ERROR_WAKE;
        /* Preserve the actual wake state; resetting sWakeState first would
         * otherwise report the generic ERROR run state (0) for every fault. */
        gSSP_EIS_CudDiagnostic.failed_state = (uint8_t)failed_wake_state;
        gSSP_EIS_CudStatus.command_status = SSP_EIS_CUD_CMD_STATUS_FAILED;
    }
    SSP_EIS_CUD_RefreshSnapshot();
}

static void SSP_EIS_StartWake(tSSPEisWakeRequest_t request)
{
    // 启动新的非阻塞唤醒序列；重复请求只更新请求来源，不重置当前阶段。
    if (sWakeState != SSP_EIS_WAKE_IDLE)
    {
        if (request != SSP_EIS_WAKE_REQUEST_BOOT)
        {
            sWakeRequest = request;
        }
        return;
    }

    SSP_EIS_InvalidateBqCommunication();
    sWakeRequest = request;
    sWakeIndex = 0u;
    sState = SSP_EIS_STATE_WAKE;
    MSP_GPIO_Write(eMSP_GPIO_AFE_TSON, 0u);
    /* A UART command can be handled immediately before SSP_EIS_Process().
     * Use a deterministic AFE power-up delay rather than relying on the
     * incidental scheduler delay that existed during boot wake-up. */
    SSP_EIS_MarkWakeWait(SSP_EIS_WAKE_AFE_POWER_DELAY);
}

static void SSP_EIS_ProcessWake(void)
{
    /* 每 10 ms 推进一步，绝不在状态机内长时间阻塞。完整顺序为：
     * AFE 供电稳定 -> WAKE ping -> 自动寻址 -> 关闭通信超时 -> 晶振启动
     * -> SLEEP-WAKE -> 状态确认 -> NVM 配置 -> 电芯数 -> PLL/数字同步。 */
    switch (sWakeState)
    {
        case SSP_EIS_WAKE_IDLE:
            return;

        case SSP_EIS_WAKE_AFE_POWER_DELAY:
            // 等待 AFE_TSON 使能后的电源稳定时间。
            if (SSP_EIS_WaitElapsed(
                    sWakeStartMs, SSP_EIS_AFE_POWER_SETTLE_MS))
            {
                sWakeState = SSP_EIS_WAKE_PING;
            }
            break;

        case SSP_EIS_WAKE_PING:
            // 产生物理 WAKE 脉冲，然后初始化 BQ 所在 SPI 通道。
            Wake798XX_PingInit();
            Wake798XX();
            MSP_SPI_Init(MSP_BQ7982X_SPI);
            SSP_EIS_MarkWakeWait(SSP_EIS_WAKE_DELAY);
            break;

        case SSP_EIS_WAKE_DELAY:
            // 等待 BQ 从低功耗状态进入可通信状态。
            if (SSP_EIS_WaitElapsed(sWakeStartMs, 135u))
            {
#if (TOTALBOARDS > 1)
                sWakeState = SSP_EIS_WAKE_CMD;
#else
                /* The known-good single-BQ build enters AutoAddress directly.
                 * CONTROL1=0x20 is only the daisy-chain wake command. */
                sWakeState = SSP_EIS_WAKE_AUTO_ADDRESS;
#endif
            }
            break;

        case SSP_EIS_WAKE_CMD:
            // 仅多板堆叠需要广播 daisy-chain 唤醒命令；单板跳过。
            if (WriteReg(0, BQ7982X_CONTROL1_OFFSET, 0x20, 1, FRMWRT_ALL_W) < 0)
            {
                SSP_EIS_FailWake();
                break;
            }
            SSP_EIS_MarkWakeWait(SSP_EIS_WAKE_CMD_DELAY);
            break;

        case SSP_EIS_WAKE_CMD_DELAY:
            if (SSP_EIS_WaitElapsed(sWakeStartMs, 60u))
            {
                sWakeState = SSP_EIS_WAKE_AUTO_ADDRESS;
            }
            break;

        case SSP_EIS_WAKE_AUTO_ADDRESS:
            // 分配并回读验证 BQ 设备地址。
            if (AutoAddress(sAddrResponse, sBQRxBuffer) != 0)
            {
                SSP_EIS_FailWake();
                break;
            }
            sWakeState = SSP_EIS_WAKE_DISABLE_TIMEOUT;
            break;

        case SSP_EIS_WAKE_DISABLE_TIMEOUT:
            // 禁用通信超时，防止低频 EIS 长测量期间 BQ 自动超时。
            if (DisableTimeout(0, &sBQDev[0], FRMWRT_ALL_W) != 0)
            {
                SSP_EIS_FailWake();
                break;
            }
            sWakeState = SSP_EIS_WAKE_CRYSTAL_START;
            break;

        case SSP_EIS_WAKE_CRYSTAL_START:
            // 只在主 BQ 打开晶振，其余板使用同步时钟。
            sBQDev[0].DevConf3.fs.crystal_en = 1u;
            for (sWakeIndex = 1u; sWakeIndex < TOTALBOARDS; sWakeIndex++)
            {
                sBQDev[sWakeIndex].DevConf3.fs.crystal_en = 0u;
            }
            if (WriteReg(
                    0, BQ7982X_DEV_CONF3_OFFSET,
                    sBQDev[0].DevConf3.reg, 1, FRMWRT_SGL_W) < 0)
            {
                SSP_EIS_FailWake();
                break;
            }
            sWakeIndex = 0u;
            sWakeState = SSP_EIS_WAKE_CRYSTAL_CTRL;
            break;

        case SSP_EIS_WAKE_CRYSTAL_CTRL:
            // 逐板发送晶振控制命令，板间用独立状态等待满足时序。
            if (sWakeIndex < TOTALBOARDS)
            {
                if (WriteReg(
                        (uint8_t)(TOTALBOARDS - 1u - sWakeIndex),
                        BQ7982X_CONTROL1_OFFSET, 0x04, 1,
                        FRMWRT_SGL_W) < 0)
                {
                    SSP_EIS_FailWake();
                    break;
                }
                sWakeIndex++;
                SSP_EIS_MarkWakeWait(SSP_EIS_WAKE_CRYSTAL_CTRL_DELAY);
            }
            else
            {
                SSP_EIS_MarkWakeWait(SSP_EIS_WAKE_CRYSTAL_DELAY);
            }
            break;

        case SSP_EIS_WAKE_CRYSTAL_CTRL_DELAY:
            if (SSP_EIS_WaitElapsed(sWakeStartMs, 1u))
            {
                sWakeState = SSP_EIS_WAKE_CRYSTAL_CTRL;
            }
            break;

        case SSP_EIS_WAKE_CRYSTAL_DELAY:
            if (SSP_EIS_WaitElapsed(sWakeStartMs, 300u))
            {
                sWakeState = SSP_EIS_WAKE_SLEEP_PING;
            }
            break;

        case SSP_EIS_WAKE_SLEEP_PING:
            // 晶振稳定后发送短 SLEEP-WAKE ping，重新建立活动通信状态。
            Wake798XX_PingInit();
            SleepWake798XX();
            MSP_SPI_Init(MSP_BQ7982X_SPI);
            SSP_EIS_MarkWakeWait(SSP_EIS_WAKE_SLEEP_DELAY);
            break;

        case SSP_EIS_WAKE_SLEEP_DELAY:
            if (SSP_EIS_WaitElapsed(sWakeStartMs, 72u))
            {
                sWakeState = SSP_EIS_WAKE_SLEEP_CMD;
            }
            break;

        case SSP_EIS_WAKE_SLEEP_CMD:
            // 广播发送唤醒后控制命令，并等待芯片内部状态切换。
            if (WriteReg(0, BQ7982X_CONTROL1_OFFSET, 0x10, 1, FRMWRT_ALL_W) < 0)
            {
                SSP_EIS_FailWake();
                break;
            }
            SSP_EIS_MarkWakeWait(SSP_EIS_WAKE_SLEEP_CMD_DELAY);
            break;

        case SSP_EIS_WAKE_SLEEP_CMD_DELAY:
            if (SSP_EIS_WaitElapsed(sWakeStartMs, 72u))
            {
                sWakeState = SSP_EIS_WAKE_READ_STATUS;
            }
            break;

        case SSP_EIS_WAKE_READ_STATUS:
            // 读取设备状态和系统故障，确认 SPI 链路及芯片响应正常。
            if ((ReadReg(
                     0, BQ7982X_DEV_STAT2_OFFSET,
                     sBQRxBuffer, 1, 0, FRMWRT_SGL_R) < 0) ||
                (ReadReg(
                     0, BQ7982X_FAULT_SYS1_OFFSET,
                     sBQRxBuffer, 1, 0, FRMWRT_SGL_R) < 0))
            {
                SSP_EIS_FailWake();
                break;
            }
            sWakeState = SSP_EIS_WAKE_NVM_CONFIG;
            break;

        case SSP_EIS_WAKE_NVM_CONFIG:
            // 写入产品所需的 BQ ADC、GPIO、EIS 和故障配置。
            if (NVM_Register_Configuration(0, &sBQDev[0]) != 0)
            {
                SSP_EIS_FailWake();
                break;
            }
            sWakeState = SSP_EIS_WAKE_APPLY_CELL_COUNT;
            break;

        case SSP_EIS_WAKE_APPLY_CELL_COUNT:
            // 将软件配置的有效电芯数写到 DEV_CONF2.NUM_CELL。
            if (BQ7982X_ApplyActiveCellCount(
                    0, &sBQDev[0], FRMWRT_ALL_W) != 0)
            {
                SSP_EIS_FailWake();
                break;
            }
            sWakeState = SSP_EIS_WAKE_VERIFY_CELL_COUNT;
            break;

        case SSP_EIS_WAKE_VERIFY_CELL_COUNT:
            // Diagnostic bypass only; the configured cell count is not verified.
            if (BQ7982X_VerifyActiveCellCount(0, sBQRxBuffer) != 0)
            {
                SSP_EIS_FailWake();
                break;
            }
            sWakeState = SSP_EIS_WAKE_PLL_SYNC;
            break;

        case SSP_EIS_WAKE_PLL_SYNC:
            // 配置 EIS 采样所需 PLL 同步方向和时钟源。
            if (PLL_Sync(0, &sBQDev[0], FRMWRT_ALL_W) != 0)
            {
                SSP_EIS_FailWake();
                break;
            }
            sWakeState = SSP_EIS_WAKE_DIGITAL_SYNC_START;
            break;

        case SSP_EIS_WAKE_DIGITAL_SYNC_START:
            // 启动数字同步计数器；多板时继续进入稳定性轮询。
            if (Digital_Sync_counter(0, &sBQDev[0], FRMWRT_ALL_W) != 0)
            {
                SSP_EIS_FailWake();
                break;
            }
            sWakeState = SSP_EIS_WAKE_GPIO20;
            break;

        case SSP_EIS_WAKE_GPIO20:
            // 配置 AFE GPIO20 到产品运行所需的高电平状态。
            if (BQ7982X_SetGpio20High(0, &sBQDev[0], FRMWRT_ALL_W) != 0)
            {
                SSP_EIS_FailWake();
                break;
            }
#if (TOTALBOARDS > 1)
            sDigitalSyncStartMs = sys_gettick();
            sLastDigitalSyncMs = sDigitalSyncStartMs;
            sWakeState = SSP_EIS_WAKE_SYNC_WAIT;
#else
            sDigitalSyncStable = true;
            SSP_EIS_FinishWake();
#endif
            break;

        case SSP_EIS_WAKE_SYNC_WAIT:
            // 多板每 10 ms 调整一次频差，稳定或超时后结束；单板直接成功。
#if (TOTALBOARDS > 1)
            if (SSP_EIS_WaitElapsed(
                    sLastDigitalSyncMs,
                    SSP_EIS_DIGITAL_SYNC_INTERVAL_MS))
            {
                sLastDigitalSyncMs = sys_gettick();
                if (DigitalSyncEvery10ms(
                        0, &sBQDev[0], sBQRxBuffer,
                        FRMWRT_ALL_R) < 0)
                {
                    SSP_EIS_FailWake();
                    break;
                }
                sDigitalSyncStable =
                    (AFE_Check_AllStable(&sBQDev[0]) != 0u);
                if (sDigitalSyncStable)
                {
                    SSP_EIS_FinishWake();
                    break;
                }
            }
            if (SSP_EIS_WaitElapsed(
                    sDigitalSyncStartMs,
                    SSP_EIS_DIGITAL_SYNC_TIMEOUT_MS))
            {
                SSP_EIS_FailWake();
            }
#else
            sDigitalSyncStable = true;
            SSP_EIS_FinishWake();
#endif
            break;

        default:
            SSP_EIS_FailWake();
            break;
    }
}

static void SSP_EIS_ServiceDigitalSync(void)
{
    // BQ 在线期间持续维护多板同步；测量中同步失败会立即中止本次 EIS。
#if (TOTALBOARDS > 1)
    if (SSP_EIS_WaitElapsed(
            sLastDigitalSyncMs, SSP_EIS_DIGITAL_SYNC_INTERVAL_MS))
    {
        sLastDigitalSyncMs = sys_gettick();
        if (DigitalSyncEvery10ms(
                0, &sBQDev[0], sBQRxBuffer, FRMWRT_ALL_R) < 0)
        {
            if ((sState == SSP_EIS_STATE_DFE_WAIT) ||
                (sState == SSP_EIS_STATE_DFT_WAIT) ||
                (sState == SSP_EIS_STATE_READ_WAIT))
            {
                SSP_EIS_AbortMeasurement("DIGITAL_SYNC", false);
            }
            else
            {
                SSP_EIS_InvalidateBqCommunication();
            }
        }
        else
        {
            sDigitalSyncStable =
                (AFE_Check_AllStable(&sBQDev[0]) != 0u);
        }
    }
#else
    sDigitalSyncStable = true;
#endif
}

static bool SSP_EIS_CommandMatches(const char *line, const char *command)
{
    return (strcmp(line, command) == 0);
}

static bool SSP_EIS_CommandHasPrefix(const char *line, const char *prefix)
{
    return (strncmp(line, prefix, strlen(prefix)) == 0);
}

static tSSPEisCommand_t SSP_EIS_ParseCommand(const char *line)
{
    /* 将一行 ASCII 命令转换为内部动作，并严格校验电芯数和频率范围。
     * 本函数不访问 BQ，只做无副作用解析。 */
    tSSPEisCommand_t command;

    memset(&command, 0, sizeof(command));
    command.action = SSP_EIS_COMMAND_NONE;

    if (SSP_EIS_CommandMatches(line, "START_EIS"))
    {
        command.action = SSP_EIS_COMMAND_START_SWEEP;
    }
    else if (SSP_EIS_CommandMatches(line, "START_SINGLE"))
    {
        command.action = SSP_EIS_COMMAND_START_SINGLE;
    }
    else if (SSP_EIS_CommandMatches(line, "STOP_EIS"))
    {
        command.action = SSP_EIS_COMMAND_STOP;
    }
    else if (SSP_EIS_CommandMatches(line, "WAKE_STACK") ||
             SSP_EIS_CommandMatches(line, "WAKE"))
    {
        command.action = SSP_EIS_COMMAND_WAKE;
    }
    else if (SSP_EIS_CommandMatches(line, "BQ_SLEEP") ||
             SSP_EIS_CommandMatches(line, "SLEEP_BQ") ||
             SSP_EIS_CommandMatches(line, "SLEEP"))
    {
        command.action = SSP_EIS_COMMAND_SLEEP;
    }
    else if (SSP_EIS_CommandMatches(line, "GET_STATUS"))
    {
        command.action = SSP_EIS_COMMAND_GET_STATUS;
    }
    else if (SSP_EIS_CommandMatches(line, "GET_VI") ||
             SSP_EIS_CommandMatches(line, "GET_MONITOR"))
    {
        command.action = SSP_EIS_COMMAND_GET_MONITOR;
    }
    else if (SSP_EIS_CommandMatches(line, "GET_BMS") ||
             SSP_EIS_CommandMatches(line, "GET_TELEMETRY"))
    {
        command.action = SSP_EIS_COMMAND_GET_BMS;
    }
    else if (SSP_EIS_CommandMatches(line, "GET_VOLTAGE"))
    {
        command.action = SSP_EIS_COMMAND_GET_VOLTAGE;
    }
    else if (SSP_EIS_CommandMatches(line, "GET_CURRENT"))
    {
        command.action = SSP_EIS_COMMAND_GET_CURRENT;
    }
    else if (SSP_EIS_CommandHasPrefix(line, "SET_CELLS:") ||
             SSP_EIS_CommandHasPrefix(line, "SET_CELL_COUNT:"))
    {
        const char *argument = SSP_EIS_CommandHasPrefix(line, "SET_CELLS:") ?
                               &line[10] : &line[15];
        char *end = NULL;
        unsigned long value = strtoul(argument, &end, 10);

        if ((end != argument) && (*end == '\0') &&
            (value >= SSP_EIS_MIN_CELL_COUNT) &&
            (value <= ACTIVECHANNELS))
        {
            command.action = SSP_EIS_COMMAND_SET_CELLS;
            command.cell_count = (uint8_t)value;
        }
        else
        {
            command.action = SSP_EIS_COMMAND_INVALID_CELLS;
        }
    }
    else if (SSP_EIS_CommandHasPrefix(line, "SET_FREQ:") ||
             SSP_EIS_CommandHasPrefix(line, "FREQ:"))
    {
        const char *argument = SSP_EIS_CommandHasPrefix(line, "SET_FREQ:") ?
                               &line[9] : &line[5];
        char *end = NULL;
        float32_t frequency_hz = (float32_t)strtof(argument, &end);

        if ((end != argument) && (*end == '\0') &&
            isfinite(frequency_hz) &&
            (frequency_hz >= SSP_EIS_MIN_FREQ_HZ) &&
            (frequency_hz <= SSP_EIS_MAX_FREQ_HZ))
        {
            command.action = SSP_EIS_COMMAND_SET_FREQ;
            command.frequency_hz = frequency_hz;
        }
        else
        {
            command.action = SSP_EIS_COMMAND_INVALID_FREQ;
        }
    }

    return command;
}

static bool SSP_EIS_VerifyAllCellCounts(void)
{
    // 逐个设备回读 NUM_CELL；任一板不一致都返回失败。
    uint8_t board;

    for (board = 0u; board < TOTALBOARDS; board++)
    {
        if (BQ7982X_VerifyActiveCellCount(board, sBQRxBuffer) != 0)
        {
            return false;
        }
    }
    return true;
}

static void SSP_EIS_HandleSetCells(uint8_t requested_count)
{
    /* 空闲时才允许改电芯数。写入或回读失败时恢复旧值；若旧值也无法
     * 恢复，则撤销 BQ 在线状态，禁止继续按错误帧长度采样。 */
    uint8_t previous_count;

    if (SSP_EIS_OperationalBusy())
    {
        SSP_EIS_SendText("ERR_CELLS:BUSY\r\n");
        return;
    }

    /* CUD APPLY_CONFIG 同时携带电芯数和频率。扫频上位机每切换一个
     * 频点都会重写配置，但绝不能因为电芯数没有变化就撤销 VCELL
     * 样本或重复写 NUM_CELL，否则会短暂产生 CELL_INVALID 并关 MOS。 */
    if (requested_count == sCellCount)
    {
        return;
    }

    previous_count = sCellCount;
    gSSP_EIS_CellDisplay.valid_mask = 0u;
    gSSP_EIS_CellDisplay.sampled_mask = 0u;
    SSP_LP_Reset(LP_EMPTY, LP_REASON_CHANGED);
    sHostScanLastHz = 0.0f;
    memset(sScanResultValid, 0, sizeof(sScanResultValid));
    DataCenter_InvalidateCellSample();
    sCellCount = BQ7982X_SetActiveCellCount(requested_count);

    if (sBqReady &&
        ((BQ7982X_ApplyActiveCellCount(
              0, &sBQDev[0], FRMWRT_ALL_W) != 0) ||
         !SSP_EIS_VerifyAllCellCounts()))
    {
        sCellCount = BQ7982X_SetActiveCellCount(previous_count);
        if ((BQ7982X_ApplyActiveCellCount(
                 0, &sBQDev[0], FRMWRT_ALL_W) != 0) ||
            !SSP_EIS_VerifyAllCellCounts())
        {
            SSP_EIS_InvalidateBqCommunication();
        }
        SSP_EIS_SendText("ERR_CELLS:BQ_VERIFY\r\n");
        return;
    }

    SSP_EIS_SendFormat(
        "ACK_CELLS,%u,%u\r\n",
        (unsigned)sCellCount,
        (unsigned)ACTIVECHANNELS);
}

static void SSP_EIS_HandleMonitorCommand(bool read_voltage, bool read_current)
{
    // 用户即时监控命令与后台监控共用同一读取/校验/DataCenter 提交流程。
    bool voltage_valid = false;
    bool current_valid = false;

    if (!sBqReady)
    {
        SSP_EIS_SendText("ERR_MONITOR:STACK_NOT_READY\r\n");
        return;
    }
    if (SSP_EIS_OperationalBusy())
    {
        SSP_EIS_SendText("ERR_MONITOR:BUSY\r\n");
        return;
    }

    if (read_voltage)
    {
        voltage_valid =
            (SSP_EIS_ReadVoltageInternal() == SSP_EIS_BQ_READ_OK);
        if (!voltage_valid)
        {
            SSP_EIS_SendText("ERR_MONITOR:VOLTAGE_READ\r\n");
            return;
        }
    }
    if (read_current)
    {
        current_valid = SSP_EIS_ReadCurrentInternal();
        if (!current_valid)
        {
            SSP_EIS_SendText("ERR_MONITOR:CURRENT_READ\r\n");
            return;
        }
    }
    SSP_EIS_ReportMonitorData(voltage_valid, current_valid);
    SSP_EIS_ReportSafetyData("MONITOR");
}

/* 统一执行 BQ Sleep/Shutdown 的安全收尾。
 * 调用者必须确保不在唤醒或 EIS 测量期间；Shutdown 前先永久撤销两路 MOS
 * 目标状态，因为 BQ 关机后不再提供任何硬件保护或监控数据。 */
static volatile bool sShutdownPending;
static volatile bool sShutdownResponseQueued;
static bool sShutdownQuiet;
static uint32_t sShutdownStartedMs;

bool SSP_EIS_IsShutdownPending(void)
{
    return sShutdownPending;
}

void SSP_EIS_ShutdownResponseQueued(void)
{
    if (sShutdownPending)
    {
        sShutdownResponseQueued = true;
    }
}

static bool SSP_EIS_ShutdownReplyFinished(void)
{
    /* Close the final reply window even if the host disconnects. */
    return sShutdownPending &&
        ((sShutdownResponseQueued && MSP_UART_IsTxIdle(eMSP_UART_COMM)) ||
         ((uint32_t)(sys_gettick() - sShutdownStartedMs) >= 2000u));
}

void SSP_EIS_ShutdownService(void)
{
    if (SSP_EIS_ShutdownReplyFinished())
    {
        sShutdownQuiet = true;
    }
}

bool SSP_EIS_ShutdownAllowsRequest(uint8_t opcode, uint8_t address,
                                  uint8_t length, uint8_t value)
{
    if (!sShutdownPending)
    {
        return true;
    }
    /* Called only after frame length and CRC validation, before any hook. */
    if ((opcode == 0x10u) && (address == 0xB0u) && (length == 1u) &&
        (value == SSP_EIS_CUD_CMD_WAKE))
    {
        return true;
    }
    /* Reconnecting is read-only and must never release sShutdownPending.
     * These registers contain MCU memory only; no BQ transactions, business
     * scheduling or output changes are needed to answer the handshake.
     * Keep the allow-list narrow: neither writes nor read/write frames pass. */
    if (opcode != 0x03u)
    {
        return false;
    }
    switch (address)
    {
        case 0x70u: /* Hardware version, seven ASCII bytes. */
        case 0x71u: /* Software version. */
            return length == 7u;
        case 0xB1u:
            return length == sizeof(gSSP_EIS_CudConfig);
        case 0xB2u:
            return length == sizeof(gSSP_EIS_CudStatus);
        case 0xB9u:
            return length == sizeof(gSSP_PROTECT_CudConfig);
        case 0xC0u:
            return length == sizeof(uint32_t);
        default:
            return false;
    }
}

static bool SSP_EIS_ManualShutdown(void)
{
    if (SSP_EIS_OperationalBusy() || !sBqReady || !SSP_BALANCE_Stop())
    {
        return false;
    }
    SSP_MOS_SetChargeEnabled(false);
    SSP_MOS_SetDischargeEnabled(false);
    SSP_MOS_Process();
    if (!SSP_EIS_StopHardware())
    {
        return false;
    }
    /* CONTROL1 (0x0204), GOTO_SHUTDOWN=0x08. WriteReg returns frame length.
     * No BQ register reads or AFE_TSON changes after this write. The main
     * loop may now suspend idle MCU peripherals while retaining UART RX. */
    if (BQ7982X_GotoShutdown(0u, FRMWRT_ALL_W) < 0)
    {
        return false;
    }
    SSP_EIS_ResetMeasurementState(SSP_EIS_STATE_IDLE);
    SSP_EIS_InvalidateBqCommunication();
    sShutdownStartedMs = sys_gettick();
    sShutdownResponseQueued = false;
    sShutdownQuiet = false;
    sShutdownPending = true;
    return true;
}

static bool SSP_EIS_EnterLowPower(bool shutdown)
{
    int8_t write_result;

    if (SSP_EIS_OperationalBusy() || !sBqReady)
    {
        return false;
    }

    if (!SSP_BALANCE_Stop())
    {
        return false;
    }

    SSP_MOS_SetChargeEnabled(false);
    SSP_MOS_SetDischargeEnabled(false);

    if (!SSP_EIS_StopHardware())
    {
        SSP_EIS_ResetMeasurementState(SSP_EIS_STATE_IDLE);
        SSP_EIS_InvalidateBqCommunication();
        MSP_GPIO_Write(eMSP_GPIO_AFE_TSON, 1u);
        return false;
    }

    write_result = shutdown ?
        BQ7982X_GotoShutdown(0u, FRMWRT_ALL_W) :
        BQ7982X_GotoSleep(0u, FRMWRT_ALL_W);
    if (write_result < 0)
    {
        SSP_EIS_ResetMeasurementState(SSP_EIS_STATE_IDLE);
        SSP_EIS_InvalidateBqCommunication();
        MSP_GPIO_Write(eMSP_GPIO_AFE_TSON, 1u);
        return false;
    }

    SSP_EIS_ResetMeasurementState(SSP_EIS_STATE_IDLE);
    SSP_EIS_InvalidateBqCommunication();
    MSP_GPIO_Write(eMSP_GPIO_AFE_TSON, 1u);
    return true;
}

/* 自动低功耗策略：严重欠压优先级高于静置休眠。
 * 总开关为 0 时，编译后的函数为空操作，绝不会写 BQ CONTROL1。 */
static void SSP_EIS_LowPowerPolicyProcess(void)
{
#if (DR19_LOW_POWER_ENABLE != 0u)
    uint32_t now = sys_gettick();
    int32_t current_ma;
    int32_t absolute_current_ma;

    if (!sBqReady || (sWakeState != SSP_EIS_WAKE_IDLE) ||
        SSP_EIS_FrequencyDomainActive())
    {
        sLowPowerLastActivityMs = now;
        sSevereUvTiming = false;
        return;
    }

    /* 只有完整且新鲜的单体样本才允许开始/维持严重欠压计时。 */
    if (DataCenter_IsCellSampleFresh() &&
        (gDataCenter.FeatVolt.volt_min > 0) &&
        (gDataCenter.FeatVolt.volt_min <= DR19_SEVERE_UV_SHUTDOWN_MV))
    {
        if (!sSevereUvTiming)
        {
            sSevereUvTiming = true;
            sSevereUvStartMs = now;
        }
        else if ((uint32_t)(now - sSevereUvStartMs) >=
                 DR19_SEVERE_UV_SHUTDOWN_DELAY_MS)
        {
            (void)SSP_EIS_EnterLowPower(true);
            sSevereUvTiming = false;
            return;
        }
    }
    else
    {
        sSevereUvTiming = false;
    }

    /* 静置必须以新鲜的快速保护电流判定。样本失效不等同于零电流。 */
    if (!DataCenter_IsCurrentSampleFreshValid())
    {
        sLowPowerLastActivityMs = now;
        return;
    }

    current_ma = DataCenter_GetBqProtectionCurrentMa();
    absolute_current_ma = (current_ma < 0) ? -current_ma : current_ma;
    if (absolute_current_ma > DR19_IDLE_SLEEP_CURRENT_MA)
    {
        sLowPowerLastActivityMs = now;
        return;
    }

    if ((uint32_t)(now - sLowPowerLastActivityMs) >=
        DR19_IDLE_SLEEP_DELAY_MS)
    {
        (void)SSP_EIS_EnterLowPower(false);
        sLowPowerLastActivityMs = now;
    }
#endif
}

static bool SSP_EIS_RequestWake(void)
{
    if (sBqReady)
    {
        if (!SSP_EIS_StopHardware())
        {
            SSP_EIS_ResetMeasurementState(SSP_EIS_STATE_ERROR);
            SSP_EIS_InvalidateBqCommunication();
            return false;
        }

        /* Release the EIS bus ownership before clearing every balancing
         * timer. BQ ready remains asserted until both operations succeed. */
        SSP_EIS_ResetMeasurementState(SSP_EIS_STATE_IDLE);
        if (!SSP_BALANCE_Stop())
        {
            return false;
        }
    }
    else
    {
        SSP_EIS_ResetMeasurementState(SSP_EIS_STATE_IDLE);
    }

    SSP_EIS_StartWake(SSP_EIS_WAKE_REQUEST_COMMAND);
    return true;
}

static void SSP_EIS_DispatchCommand(const tSSPEisCommand_t *command)
{
    /* 命令执行入口。所有会访问 BQ 的动作都先检查在线/忙状态，保证
     * EIS 独占期间不会插入普通监控读写。 */
    switch (command->action)
    {
        case SSP_EIS_COMMAND_START_SWEEP:
            if (!sBqReady)
            {
                SSP_EIS_SendText("ERR_START:STACK_NOT_READY\r\n");
            }
            else if (SSP_EIS_OperationalBusy())
            {
                SSP_EIS_SendText("ERR_START:BUSY\r\n");
            }
            else
            {
                if (!SSP_EIS_StartSweep())
                {
                    SSP_EIS_SendText("ERR_START:INTERLOCK\r\n");
                }
            }
            break;

        case SSP_EIS_COMMAND_START_SINGLE:
            if (!sBqReady)
            {
                SSP_EIS_SendText("ERR_START:STACK_NOT_READY\r\n");
            }
            else if (SSP_EIS_OperationalBusy())
            {
                SSP_EIS_SendText("ERR_START:BUSY\r\n");
            }
            else
            {
                if (!SSP_EIS_StartSingle(sSingleFreqHz))
                {
                    SSP_EIS_SendText("ERR_START:INTERLOCK\r\n");
                }
            }
            break;

        case SSP_EIS_COMMAND_STOP:
            if (SSP_EIS_Stop())
            {
                SSP_EIS_SendText("ACK_STOP\r\n");
            }
            else
            {
                SSP_EIS_SendText("ERR_STOP:WRITE\r\n");
            }
            break;

        case SSP_EIS_COMMAND_WAKE:
            if (!SSP_EIS_RequestWake())
            {
                SSP_EIS_SendText("ERR_WAKE:INTERLOCK\r\n");
            }
            break;

        case SSP_EIS_COMMAND_SLEEP:
            // 停测量、让 BQ 进入 Sleep、撤销全部 BQ 样本并关闭 AFE 接口。
#if (DR19_LOW_POWER_ENABLE == 0u)
            /* 代码已经接好，但当前总开关关闭，保证调试阶段不会实际休眠。 */
            SSP_EIS_SendText("ERR_SLEEP:DISABLED\r\n");
            break;
#else
            if (SSP_EIS_EnterLowPower(false))
            {
                SSP_EIS_SendText("ACK_SLEEP\r\n");
            }
            else
            {
                SSP_EIS_SendText("ERR_SLEEP:BUSY_OR_WRITE\r\n");
            }
            break;
#endif

        case SSP_EIS_COMMAND_GET_STATUS:
            SSP_EIS_ReportStatus();
            break;

        case SSP_EIS_COMMAND_GET_MONITOR:
            SSP_EIS_HandleMonitorCommand(true, true);
            break;

        case SSP_EIS_COMMAND_GET_BMS:
            if (!sBqReady)
            {
                SSP_EIS_SendText("ERR_BMS:STACK_NOT_READY\r\n");
            }
            else if (SSP_EIS_OperationalBusy())
            {
                SSP_EIS_SendText("ERR_BMS:BUSY\r\n");
            }
            else if (SSP_EIS_ReadVoltageInternal() != SSP_EIS_BQ_READ_OK)
            {
                SSP_EIS_SendText("ERR_BMS:VOLTAGE_READ\r\n");
            }
            else
            {
                bool current_valid = SSP_EIS_ReadCurrentInternal();
                if (!current_valid)
                {
                    SSP_EIS_SendText("ERR_BMS:CURRENT_READ\r\n");
                }
                else
                {
                    DataCenter_Process();
                    SSP_EIS_ReportBmsData("IDLE");
                    SSP_EIS_ReportCurrentData("IDLE");
                    SSP_EIS_ReportSafetyData("IDLE");
                }
            }
            break;

        case SSP_EIS_COMMAND_GET_VOLTAGE:
            SSP_EIS_HandleMonitorCommand(true, false);
            break;

        case SSP_EIS_COMMAND_GET_CURRENT:
            SSP_EIS_HandleMonitorCommand(false, true);
            break;

        case SSP_EIS_COMMAND_SET_CELLS:
            SSP_EIS_HandleSetCells(command->cell_count);
            break;

        case SSP_EIS_COMMAND_SET_FREQ:
            if (SSP_EIS_OperationalBusy())
            {
                SSP_EIS_SendText("ERR_FREQ:BUSY\r\n");
            }
            else
            {
                sSingleFreqHz = command->frequency_hz;
            }
            break;

        case SSP_EIS_COMMAND_INVALID_CELLS:
            SSP_EIS_SendFormat(
                "ERR_CELLS:RANGE,%u,%u\r\n",
                (unsigned)SSP_EIS_MIN_CELL_COUNT,
                (unsigned)ACTIVECHANNELS);
            break;

        case SSP_EIS_COMMAND_INVALID_FREQ:
            SSP_EIS_SendText("ERR_FREQ:RANGE\r\n");
            break;

        default:
            break;
    }
}

void SSP_EIS_CUD_CommandWritten(void)
{
    if (sShutdownPending)
    {
        if (gSSP_EIS_CudCommand != SSP_EIS_CUD_CMD_WAKE)
        {
            return;
        }
        /* Resume MCU scheduling first. BQ wake executes later in task context. */
        sShutdownPending = false;
        sShutdownQuiet = false;
        sShutdownResponseQueued = false;
    }
    /* UART Hook 中只原子地保存命令。真正的 BQ/SPI 操作在
     * SSP_EIS_CUD_CommandProcess() 中执行。 */
    /* 任一上位机写命令都属于用户活动，静置休眠从此刻重新计时。 */
    sLowPowerLastActivityMs = sys_gettick();

    if (sCudCommandPending)
    {
        gSSP_EIS_CudStatus.last_command = gSSP_EIS_CudCommand;
        gSSP_EIS_CudStatus.command_status = SSP_EIS_CUD_CMD_STATUS_BUSY;
        return;
    }

    sCudPendingCommand = gSSP_EIS_CudCommand;
    sCudCommandPending = true;
    gSSP_EIS_CudStatus.last_command = sCudPendingCommand;
    gSSP_EIS_CudStatus.command_sequence++;
    gSSP_EIS_CudStatus.command_status = SSP_EIS_CUD_CMD_STATUS_PENDING;
}

void SSP_EIS_CUD_CommandProcess(void)
{
    uint8_t command;
    tSSPEisCommand_t internal_command;
    float32_t requested_frequency_hz;

    if (!sCudCommandPending)
    {
        return;
    }

    command = sCudPendingCommand;
    sCudCommandPending = false;
    memset(&internal_command, 0, sizeof(internal_command));

    switch (command)
    {
        case SSP_EIS_CUD_CMD_WAKE:
            gSSP_EIS_CudStatus.command_status = SSP_EIS_RequestWake() ?
                SSP_EIS_CUD_CMD_STATUS_ACCEPTED :
                SSP_EIS_CUD_CMD_STATUS_FAILED;
            break;

        case SSP_EIS_CUD_CMD_SHUTDOWN:
            if (SSP_EIS_OperationalBusy())
            {
                gSSP_EIS_CudStatus.command_status = SSP_EIS_CUD_CMD_STATUS_BUSY;
            }
            else if (!sBqReady)
            {
                gSSP_EIS_CudStatus.command_status = SSP_EIS_CUD_CMD_STATUS_NOT_READY;
            }
            else
            {
                gSSP_EIS_CudStatus.command_status = SSP_EIS_ManualShutdown() ?
                    SSP_EIS_CUD_CMD_STATUS_COMPLETED : SSP_EIS_CUD_CMD_STATUS_FAILED;
            }
            break;

        case SSP_EIS_CUD_CMD_SLEEP:
#if (DR19_LOW_POWER_ENABLE == 0u)
            gSSP_EIS_CudStatus.command_status =
                SSP_EIS_CUD_CMD_STATUS_DISABLED;
#else
            if (SSP_EIS_OperationalBusy())
            {
                gSSP_EIS_CudStatus.command_status = SSP_EIS_CUD_CMD_STATUS_BUSY;
            }
            else if (!sBqReady)
            {
                gSSP_EIS_CudStatus.command_status = SSP_EIS_CUD_CMD_STATUS_NOT_READY;
            }
            else
            {
                gSSP_EIS_CudStatus.command_status =
                    SSP_EIS_EnterLowPower(false) ?
                    SSP_EIS_CUD_CMD_STATUS_COMPLETED :
                    SSP_EIS_CUD_CMD_STATUS_FAILED;
            }
#endif
            break;

        case SSP_EIS_CUD_CMD_START_SINGLE:
            requested_frequency_hz =
                (float32_t)gSSP_EIS_CudConfig.frequency_millihz / 1000.0f;
            if (!isfinite(requested_frequency_hz) ||
                (requested_frequency_hz < SSP_EIS_MIN_FREQ_HZ) ||
                (requested_frequency_hz > SSP_EIS_MAX_FREQ_HZ))
            {
                gSSP_EIS_CudStatus.command_status =
                    SSP_EIS_CUD_CMD_STATUS_INVALID_PARAMETER;
            }
            else if (!sBqReady)
            {
                gSSP_EIS_CudStatus.command_status = SSP_EIS_CUD_CMD_STATUS_NOT_READY;
            }
            else if (SSP_EIS_OperationalBusy())
            {
                gSSP_EIS_CudStatus.command_status = SSP_EIS_CUD_CMD_STATUS_BUSY;
            }
            else
            {
                sSingleFreqHz = requested_frequency_hz;
                gSSP_EIS_CudStatus.command_status =
                    SSP_EIS_StartSingle(sSingleFreqHz) ?
                    SSP_EIS_CUD_CMD_STATUS_ACCEPTED :
                    SSP_EIS_CUD_CMD_STATUS_FAILED;
            }
            break;

        case SSP_EIS_CUD_CMD_START_SWEEP:
            if (!sBqReady)
            {
                gSSP_EIS_CudStatus.command_status = SSP_EIS_CUD_CMD_STATUS_NOT_READY;
            }
            else if (SSP_EIS_OperationalBusy())
            {
                gSSP_EIS_CudStatus.command_status = SSP_EIS_CUD_CMD_STATUS_BUSY;
            }
            else
            {
                gSSP_EIS_CudStatus.command_status = SSP_EIS_StartSweep() ?
                    SSP_EIS_CUD_CMD_STATUS_ACCEPTED :
                    SSP_EIS_CUD_CMD_STATUS_FAILED;
            }
            break;

        case SSP_EIS_CUD_CMD_STOP:
            gSSP_EIS_CudStatus.command_status = SSP_EIS_Stop() ?
                SSP_EIS_CUD_CMD_STATUS_COMPLETED :
                SSP_EIS_CUD_CMD_STATUS_FAILED;
            break;

        case SSP_EIS_CUD_CMD_APPLY_CONFIG:
            requested_frequency_hz =
                (float32_t)gSSP_EIS_CudConfig.frequency_millihz / 1000.0f;
            if ((gSSP_EIS_CudConfig.cell_count < SSP_EIS_MIN_CELL_COUNT) ||
                (gSSP_EIS_CudConfig.cell_count > ACTIVECHANNELS) ||
                !isfinite(requested_frequency_hz) ||
                (requested_frequency_hz < SSP_EIS_MIN_FREQ_HZ) ||
                (requested_frequency_hz > SSP_EIS_MAX_FREQ_HZ))
            {
                gSSP_EIS_CudStatus.command_status =
                    SSP_EIS_CUD_CMD_STATUS_INVALID_PARAMETER;
            }
            else if (SSP_EIS_OperationalBusy())
            {
                gSSP_EIS_CudStatus.command_status = SSP_EIS_CUD_CMD_STATUS_BUSY;
            }
            else
            {
                internal_command.action = SSP_EIS_COMMAND_SET_CELLS;
                internal_command.cell_count = gSSP_EIS_CudConfig.cell_count;
                SSP_EIS_DispatchCommand(&internal_command);
                if (sCellCount == gSSP_EIS_CudConfig.cell_count)
                {
                    sSingleFreqHz = requested_frequency_hz;
                    gSSP_EIS_CudStatus.command_status =
                        SSP_EIS_CUD_CMD_STATUS_COMPLETED;
                }
                else
                {
                    gSSP_EIS_CudStatus.command_status =
                        SSP_EIS_CUD_CMD_STATUS_FAILED;
                }
            }
            break;

        case SSP_EIS_CUD_CMD_REFRESH_BMS:
            if (!sBqReady)
            {
                gSSP_EIS_CudStatus.command_status = SSP_EIS_CUD_CMD_STATUS_NOT_READY;
            }
            else if (SSP_EIS_OperationalBusy())
            {
                gSSP_EIS_CudStatus.command_status = SSP_EIS_CUD_CMD_STATUS_BUSY;
            }
            else
            {
                internal_command.action = SSP_EIS_COMMAND_GET_BMS;
                SSP_EIS_DispatchCommand(&internal_command);
                SSP_EIS_CUD_RefreshSnapshot();
                gSSP_EIS_CudStatus.command_status =
                    (sBqReady && DataCenter_IsCellSampleFresh() &&
                     DataCenter_IsCurrentSampleFreshValid()) ?
                    SSP_EIS_CUD_CMD_STATUS_COMPLETED :
                    SSP_EIS_CUD_CMD_STATUS_FAILED;
            }
            break;

        case SSP_EIS_CUD_CMD_FINISH_PLATING_SCAN:
            if (SSP_EIS_OperationalBusy() || SSP_LP_ReplayBusy())
                gSSP_EIS_CudStatus.command_status = SSP_EIS_CUD_CMD_STATUS_BUSY;
            else
                gSSP_EIS_CudStatus.command_status = SSP_LP_EndScan() ?
                    SSP_EIS_CUD_CMD_STATUS_COMPLETED : SSP_EIS_CUD_CMD_STATUS_NOT_READY;
            break;

        case SSP_EIS_CUD_CMD_CLEAR_RESULTS:
            if (SSP_EIS_OperationalBusy())
            {
                gSSP_EIS_CudStatus.command_status = SSP_EIS_CUD_CMD_STATUS_BUSY;
                break;
            }
            SSP_LP_Reset(LP_EMPTY, 0u);
            sHostScanLastHz = 0.0f;
            memset(&gSSP_EIS_CudImpedance, 0, sizeof(gSSP_EIS_CudImpedance));
            memset(&gSSP_EIS_CudExcitation, 0, sizeof(gSSP_EIS_CudExcitation));
            memset(&gSSP_EIS_CudSweepWindow, 0, sizeof(gSSP_EIS_CudSweepWindow));
            memset(&gSSP_EIS_CudDiagnostic, 0, sizeof(gSSP_EIS_CudDiagnostic));
            memset(sScanResultValid, 0, sizeof(sScanResultValid));
            gSSP_EIS_CudSweepSelector = 0u;
            gSSP_EIS_CudStatus.command_status = SSP_EIS_CUD_CMD_STATUS_COMPLETED;
            break;

        case SSP_EIS_CUD_CMD_CHARGE_MOS_ON:
            SSP_MOS_SetChargeEnabled(true);
            gSSP_EIS_CudStatus.command_status = SSP_EIS_CUD_CMD_STATUS_COMPLETED;
            break;

        case SSP_EIS_CUD_CMD_CHARGE_MOS_OFF:
            SSP_MOS_SetChargeEnabled(false);
            gSSP_EIS_CudStatus.command_status = SSP_EIS_CUD_CMD_STATUS_COMPLETED;
            break;

        case SSP_EIS_CUD_CMD_DISCHARGE_MOS_ON:
            SSP_MOS_SetDischargeEnabled(true);
            gSSP_EIS_CudStatus.command_status = SSP_EIS_CUD_CMD_STATUS_COMPLETED;
            break;

        case SSP_EIS_CUD_CMD_DISCHARGE_MOS_OFF:
            SSP_MOS_SetDischargeEnabled(false);
            gSSP_EIS_CudStatus.command_status = SSP_EIS_CUD_CMD_STATUS_COMPLETED;
            break;

        case SSP_EIS_CUD_CMD_NONE:
        default:
            gSSP_EIS_CudStatus.command_status =
                SSP_EIS_CUD_CMD_STATUS_INVALID_COMMAND;
            break;
    }

    SSP_EIS_CUD_RefreshSnapshot();
}

void SSP_EIS_Init(void)
{
    SSP_LP_Init();
    memset(&gSSP_EIS_CellDisplay, 0, sizeof(gSSP_EIS_CellDisplay));
    /* 初始化只建立软件镜像和 fail-closed 状态，不主动唤醒 BQ。
     * 上位机发送 WAKE_STACK 后才开始真实硬件初始化。 */
    memset(sBQDev, 0, sizeof(sBQDev));
    memset(&sBQSta, 0, sizeof(sBQSta));
    memset(sAddrResponse, 0, sizeof(sAddrResponse));
    memset(sBQRxBuffer, 0, sizeof(sBQRxBuffer));
    BQParamInit(&sBQDev[0], &sBQSta);

    sCellCount = BQ7982X_SetActiveCellCount(
        SSP_EIS_ClampCellCount(DR19_CELL_COUNT));
    sSweepResultCellCount = sCellCount;
    memset(sScanResultValid, 0, sizeof(sScanResultValid));
    sState = SSP_EIS_STATE_IDLE;
    sWakeState = SSP_EIS_WAKE_IDLE;
    sWakeRequest = SSP_EIS_WAKE_REQUEST_BOOT;
    SSP_EIS_InvalidateBqCommunication();
    sSweepActive = false;
    sStartPending = false;
    sScanIndex = 0u;
    sCurrentFreqTestCount = 0u;
    sDiscardLongLine = false;
    sAsciiPending = false;
    sAsciiObservedLength = 0u;
    sAsciiLastProgressMs = 0u;
    gSSP_EIS_CudCommand = SSP_EIS_CUD_CMD_NONE;
    memset(&gSSP_EIS_CudConfig, 0, sizeof(gSSP_EIS_CudConfig));
    memset(&gSSP_EIS_CudStatus, 0, sizeof(gSSP_EIS_CudStatus));
    memset(&gSSP_EIS_CudMonitor, 0, sizeof(gSSP_EIS_CudMonitor));
    memset(&gSSP_EIS_CudImpedance, 0, sizeof(gSSP_EIS_CudImpedance));
    memset(&gSSP_EIS_CudExcitation, 0, sizeof(gSSP_EIS_CudExcitation));
    memset(&gSSP_EIS_CudSweepWindow, 0, sizeof(gSSP_EIS_CudSweepWindow));
    memset(&gSSP_EIS_CudDiagnostic, 0, sizeof(gSSP_EIS_CudDiagnostic));
    gSSP_EIS_CudSweepSelector = 0u;
    gSSP_EIS_CudConfig.cell_count = sCellCount;
    gSSP_EIS_CudConfig.frequency_millihz =
        SSP_EIS_FrequencyToMilliHz(sSingleFreqHz);
    gSSP_EIS_CudStatus.command_status = SSP_EIS_CUD_CMD_STATUS_IDLE;
    sCudCommandPending = false;
    sCudPendingCommand = SSP_EIS_CUD_CMD_NONE;
    sShutdownPending = false;
    sShutdownQuiet = false;
    sShutdownResponseQueued = false;
    sCudResultSequence = 0u;
    sLowPowerLastActivityMs = sys_gettick();
    sSevereUvStartMs = 0u;
    sSevereUvTiming = false;
    SSP_EIS_ResetTiming();
    /* 0 enables the AFE interface; keep it off until WAKE_STACK/WAKE. */
    MSP_GPIO_Write(eMSP_GPIO_AFE_TSON, 1u);
    MSP_GPIO_Write(eMSP_GPIO_CAP_SW, 0u);
    SSP_EIS_CUD_RefreshSnapshot();
}

void SSP_EIS_CommandProcess(void)
{
    /* 从 UART 环形 DMA 缓冲区提取一行可打印 ASCII。二进制数据留给
     * PS_UART_JUDGE；超长或长期未结束的半帧会被丢弃，避免阻塞路由。 */
#ifdef MSP_USED_MODULE_UART
    uint8_t *ptr1;
    uint8_t *ptr2;
    uint16_t len1;
    uint16_t len2;
    uint16_t total;
    uint16_t scan_index;
    uint16_t commit_len;
    char line[SSP_EIS_UART_LINE_MAX];
    bool terminated = false;
    tSSPEisCommand_t command;

    if (!MSP_UART_GetPack(
            eMSP_UART_COMM, &ptr1, &len1, &ptr2, &len2, 2u))
    {
        return;
    }

    total = (uint16_t)(len1 + len2);
    if (total == 0u)
    {
        return;
    }

    if (sDiscardLongLine)
    {
        sAsciiPending = false;
        for (scan_index = 0u; scan_index < total; scan_index++)
        {
            char c = (char)MSP_UART_LinearReadData(
                ptr1, len1, ptr2, len2, scan_index);
            if ((c == '\r') || (c == '\n'))
            {
                terminated = true;
                break;
            }
            if (((uint8_t)c < 0x20u) || ((uint8_t)c > 0x7Eu))
            {
                if (scan_index > 0u)
                {
                    MSP_UART_RX_Commit(eMSP_UART_COMM, scan_index);
                }
                sDiscardLongLine = false;
                return;
            }
        }

        if (!terminated)
        {
            MSP_UART_RX_Commit(eMSP_UART_COMM, total);
            return;
        }

        commit_len = (uint16_t)(scan_index + 1u);
        while (commit_len < total)
        {
            char c = (char)MSP_UART_LinearReadData(
                ptr1, len1, ptr2, len2, commit_len);
            if ((c != '\r') && (c != '\n'))
            {
                break;
            }
            commit_len++;
        }
        MSP_UART_RX_Commit(eMSP_UART_COMM, commit_len);
        sDiscardLongLine = false;
        return;
    }

    for (scan_index = 0u; scan_index < total; scan_index++)
    {
        char c = (char)MSP_UART_LinearReadData(
            ptr1, len1, ptr2, len2, scan_index);
        if ((c == '\r') || (c == '\n'))
        {
            terminated = true;
            break;
        }
        if (((uint8_t)c < 0x20u) || ((uint8_t)c > 0x7Eu))
        {
            /* Leave binary input for PS_UART_JUDGE. */
            sAsciiPending = false;
            return;
        }
    }

    if (!terminated)
    {
        if (total >= SSP_EIS_UART_LINE_MAX)
        {
            sAsciiPending = false;
            sDiscardLongLine = true;
            MSP_UART_RX_Commit(eMSP_UART_COMM, total);
            SSP_EIS_SendText("ERR_COMMAND:TOO_LONG\r\n");
        }
        else if (!sAsciiPending || (sAsciiObservedLength != total))
        {
            sAsciiPending = true;
            sAsciiObservedLength = total;
            sAsciiLastProgressMs = sys_gettick();
        }
        else if ((uint32_t)(sys_gettick() - sAsciiLastProgressMs) >=
                 SSP_EIS_ASCII_PENDING_TIMEOUT_MS)
        {
            MSP_UART_RX_Commit(eMSP_UART_COMM, total);
            sAsciiPending = false;
            sAsciiObservedLength = 0u;
        }
        return;
    }

    sAsciiPending = false;
    sAsciiObservedLength = 0u;

    commit_len = (uint16_t)(scan_index + 1u);
    while (commit_len < total)
    {
        char c = (char)MSP_UART_LinearReadData(
            ptr1, len1, ptr2, len2, commit_len);
        if ((c != '\r') && (c != '\n'))
        {
            break;
        }
        commit_len++;
    }

    if (scan_index >= SSP_EIS_UART_LINE_MAX)
    {
        MSP_UART_RX_Commit(eMSP_UART_COMM, commit_len);
        SSP_EIS_SendText("ERR_COMMAND:TOO_LONG\r\n");
        return;
    }

    for (total = 0u; total < scan_index; total++)
    {
        line[total] = (char)MSP_UART_LinearReadData(
            ptr1, len1, ptr2, len2, total);
    }
    line[scan_index] = '\0';

    command = SSP_EIS_ParseCommand(line);
    if (command.action == SSP_EIS_COMMAND_NONE)
    {
        MSP_UART_RX_Commit(eMSP_UART_COMM, commit_len);
        return;
    }

    MSP_UART_RX_Commit(eMSP_UART_COMM, commit_len);
    SSP_EIS_DispatchCommand(&command);
#endif
}

void SSP_EIS_WakeStack(void)
{
    // 内部唤醒入口：只有 BQ 尚未在线时才启动唤醒状态机。
    if (!sBqReady)
    {
        SSP_EIS_StartWake(SSP_EIS_WAKE_REQUEST_BOOT);
    }
}

static bool SSP_EIS_StopBalanceBeforeMeasurement(void)
{
    if (!SSP_BALANCE_Stop())
    {
        return false;
    }
    /* Give the analog inputs a full quiet interval after the final balance
     * stop write, including when software already considers balance idle.
     * Do this before setting sStartPending/sSweepActive and taking ownership
     * of the BQ bus. SysTick/UART interrupts remain enabled during the wait. */
    Delay_ms(DR19_BALANCE_SAMPLE_SETTLE_MS);
    return true;
}

bool SSP_EIS_StartSweep(void)
{
    // 准备完整频率表扫频；若 BQ 未在线，先唤醒，完成后自动继续测量。
    if (SSP_EIS_OperationalBusy() || SSP_LP_ReplayBusy())
    {
        return false;
    }

    /* Cell balancing changes VCELL during excitation. Stop and clear every
     * channel before this function makes the EIS request exclusive. */
    if (sBqReady && !SSP_EIS_StopBalanceBeforeMeasurement())
    {
        return false;
    }

    /* EIS controls CAP_SW/PWM only; it must never create a MOS open pulse. */
    SSP_LP_BeginScan();
    sHostScanLastHz = 0.0f;
    SSP_MOS_CancelWakeAutoEnable();
    sSweepActive = true;
    sScanIndex = 0u;
    sCurrentFreqTestCount = 0u;
    sStartPending = true;
    sSweepResultCellCount = sCellCount;
    memset(sScanResultValid, 0, sizeof(sScanResultValid));

    if (!sBqReady)
    {
        SSP_EIS_StartWake(SSP_EIS_WAKE_REQUEST_BOOT);
        return true;
    }
    return SSP_EIS_StartPendingMeasurement();
}

bool SSP_EIS_StartSingle(float32_t frequency_hz)
{
    // 校验单频范围并设置待启动标志；实际配置在 StartPendingMeasurement 中完成。
    if (!isfinite(frequency_hz) ||
        (frequency_hz < SSP_EIS_MIN_FREQ_HZ) ||
        (frequency_hz > SSP_EIS_MAX_FREQ_HZ) ||
        SSP_LP_ReplayBusy() ||
        SSP_EIS_OperationalBusy())
    {
        return false;
    }

    if (sBqReady && !SSP_EIS_StopBalanceBeforeMeasurement())
    {
        return false;
    }

    /* Preserve the charge/discharge MOS states present before measurement. */
    /* Acquisition boundaries are explicit: clear/start sweep/stop/reset.
     * Arbitrary point order, repeats and time gaps do not invalidate a spectrum.
     * Manual points share the displayed acquisition until the user clears it. */
    if (sHostScanLastHz == 0.0f)
    {
        memset(sScanResultValid, 0, sizeof(sScanResultValid));
        sSweepResultCellCount = sCellCount;
        SSP_LP_BeginScan();
    }
    sHostScanLastHz = frequency_hz;
    SSP_MOS_CancelWakeAutoEnable();
    sSingleFreqHz = frequency_hz;
    sSweepActive = false;
    sCurrentFreqTestCount = 0u;
    sStartPending = true;

    if (!sBqReady)
    {
        SSP_EIS_StartWake(SSP_EIS_WAKE_REQUEST_BOOT);
        return true;
    }
    return SSP_EIS_StartPendingMeasurement();
}

bool SSP_EIS_Stop(void)
{
    // 停止当前 EIS，恢复监控 ADC，清除唤醒/扫频状态；失败则撤销 BQ 在线状态。
    bool stop_ok = SSP_EIS_StopHardware();

    if (stop_ok && sBqReady)
    {
        stop_ok = SSP_EIS_ClearLatchedEisFaults();
    }
    if (stop_ok && sBqReady)
    {
        stop_ok = SSP_EIS_RestoreMonitorAdc();
    }

    sWakeState = SSP_EIS_WAKE_IDLE;
    sWakeRequest = SSP_EIS_WAKE_REQUEST_BOOT;
    SSP_EIS_ResetMeasurementState(SSP_EIS_STATE_IDLE);
    if (!stop_ok)
    {
        SSP_EIS_InvalidateBqCommunication();
    }
    return stop_ok;
}

bool SSP_EIS_ReplayBegin(void)
{
    if (SSP_EIS_OperationalBusy()) return false;
    memset(sScanResultValid, 0, sizeof(sScanResultValid));
    sHostScanLastHz = 0.0f;
    return true;
}
LP_Point *SSP_EIS_ReplayBuffer(void) { return sScanShared.replay; }

tSSPEisBqReadResult_t SSP_EIS_ReadBqSample(void)
{
    // 提供给后台 BQ 监控器；EIS 或唤醒占用总线时返回 BUSY，不发生 SPI 访问。
    if (!sBqReady || SSP_EIS_OperationalBusy())
    {
        return SSP_EIS_BQ_READ_BUSY;
    }
    return SSP_EIS_ReadVoltageInternal();
}

void SSP_EIS_TelemetryProcess(void)
{
    /* 不再主动发送 ASCII 遥测。这里只刷新 CUD 寄存器快照；上位机按需
     * 读取 0x80、0x90~0x96、0xB2~0xB8。 */
    SSP_EIS_CUD_RefreshSnapshot();
}

void SSP_EIS_Process(void)
{
    /* 10 ms 主状态机：优先推进唤醒，再维护数字同步和待启动请求，最后
     * 根据 DFE/DFT 等待时间推进测量。所有阶段均带总超时和 DFT 超时。 */
    uint32_t now = sys_gettick();

    if (sWakeState != SSP_EIS_WAKE_IDLE)
    {
        SSP_EIS_ProcessWake();
        return;
    }
    if (!sBqReady)
    {
        return;
    }

    SSP_EIS_LowPowerPolicyProcess();
    if (!sBqReady)
    {
        /* 自动 Sleep/Shutdown 成功后已撤销 BQ 在线状态。 */
        return;
    }

    SSP_EIS_ServiceDigitalSync();
    if (!sBqReady)
    {
        SSP_EIS_ResetMeasurementState(SSP_EIS_STATE_ERROR);
        return;
    }
    SSP_EIS_StartPendingMeasurement();

    if ((sState != SSP_EIS_STATE_DFE_WAIT) &&
        (sState != SSP_EIS_STATE_DFT_WAIT) &&
        (sState != SSP_EIS_STATE_READ_WAIT))
    {
        return;
    }

    if ((sTotalTimeoutMs > 0u) &&
        ((uint32_t)(now - sMeasurementStartMs) >= sTotalTimeoutMs))
    {
        SSP_EIS_AbortMeasurement("TOTAL_TIMEOUT", true);
        return;
    }

    if (((sState == SSP_EIS_STATE_DFT_WAIT) ||
         (sState == SSP_EIS_STATE_READ_WAIT)) &&
        (sDftTimeoutMs > 0u) &&
        ((uint32_t)(now - sDftStartMs) >= sDftTimeoutMs))
    {
        SSP_EIS_AbortMeasurement("DFT_TIMEOUT", true);
        return;
    }

    if ((sState == SSP_EIS_STATE_DFE_WAIT) &&
        ((uint32_t)(now - sStageStartMs) >=
         SSP_EIS_SecondsToMs(sBQDev[0].dfe_wait_time)))
    {
        // DFE 已稳定，触发 SMART_FREEZE 固定采样窗口并开始等待 DFT。
        if (EIS_SMART_FREEZE(
                0, &sBQDev[0], sBQRxBuffer, FRMWRT_ALL_R) != 0)
        {
            SSP_EIS_AbortMeasurement("SMART_FREEZE", true);
            return;
        }
        sDftStartMs = sys_gettick();
        sStageStartMs = sDftStartMs;
        sState = SSP_EIS_STATE_DFT_WAIT;
        return;
    }

    if ((sState == SSP_EIS_STATE_DFT_WAIT) &&
        ((uint32_t)(now - sStageStartMs) >=
         SSP_EIS_SecondsToMs(sBQDev[0].dft_wait_time)))
    {
        // 达到预计 DFT 时间后读取状态及结果；若未就绪会进入 READ_WAIT 轮询。
        SSP_EIS_ReadResult();
        return;
    }

    if ((sState == SSP_EIS_STATE_READ_WAIT) &&
        ((uint32_t)(now - sStageStartMs) >=
         SSP_EIS_RESULT_POLL_INTERVAL_MS))
    {
        SSP_EIS_ReadResult();
        return;
    }

    /* 只有本轮没有执行 SMART_FREEZE 或 DFT 结果事务时，才在等待空档
     * 插入一次低速时域快照，所有 SPI 访问均由本状态机串行发起。 */
    SSP_EIS_ServiceTimeDomainSnapshot(now);
}

tSSPEisState_t SSP_EIS_GetState(void)
{
    return sState;
}

bool SSP_EIS_IsBqReady(void)
{
    return sBqReady;
}

bool SSP_EIS_IsMeasuringExclusive(void)
{
    return SSP_EIS_OperationalBusy();
}

uint8_t SSP_EIS_GetCellCount(void)
{
    return sCellCount;
}

uint8_t SSP_EIS_GetSweepPointCount(void)
{
    return (uint8_t)SSP_EIS_SCAN_FREQ_COUNT;
}

bool SSP_EIS_GetSweepResult(
    uint8_t frequency_index, uint16_t logical_channel,
    tSSPEisResult_t *result)
{
    // 对外按“频点索引+逻辑通道”读取已经完成并标记有效的扫频缓存。
    uint16_t board;
    uint16_t cell;
    uint16_t storage_index;

    if ((result == NULL) ||
        (frequency_index >= SSP_EIS_SCAN_FREQ_COUNT) ||
        !sScanResultValid[frequency_index] ||
        (sSweepResultCellCount == 0u) ||
        (logical_channel >=
         ((uint16_t)sSweepResultCellCount * (uint16_t)TOTALBOARDS)))
    {
        return false;
    }

    board = logical_channel / (uint16_t)sSweepResultCellCount;
    cell = logical_channel % (uint16_t)sSweepResultCellCount;
    storage_index = (uint16_t)(board * (uint16_t)ACTIVECHANNELS + cell);

    result->frequency_hz = sScanActualHz[frequency_index];
    result->real = sScanResultReal[frequency_index][storage_index];
    result->imag = sScanResultImag[frequency_index][storage_index];
    result->magnitude =
        sScanResultMagnitude[frequency_index][storage_index];
    result->phase = sScanResultPhase[frequency_index][storage_index];
    return true;
}

bq7982x_dev_t* SSP_EIS_GetDevice(void)
{
    // 仅供同一 SSP 层的监控器共享 BQ 软件镜像，调用前必须确认 IsBqReady。
    return &sBQDev[0];
}
