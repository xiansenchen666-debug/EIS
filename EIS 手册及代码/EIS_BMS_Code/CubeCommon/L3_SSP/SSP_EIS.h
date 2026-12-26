#ifndef __SSP_EIS_H__
#define __SSP_EIS_H__

#include <stdint.h>
#include <stdbool.h>
#include "BSP_BQ7982X_DATA_TYPES.h"
#include "BSP_BQ7982X.h"
#include "SSP_PLATING_Z1.h"

/*
 * BQ/EIS 业务控制器公开接口。
 * 本模块同时管理 BQ 在线状态、唤醒状态机、EIS 测量状态和 SPI 独占权。
 * 其他模块在访问共享 BQ 设备镜像前必须先检查 SSP_EIS_IsBqReady()。
 */
#ifndef _FLOAT32_T_DEFINED
#define _FLOAT32_T_DEFINED
typedef float float32_t;
typedef double float64_t;
#endif

typedef enum
{
    SSP_EIS_STATE_IDLE = 0,  // 空闲，可接受监控或新测量。
    SSP_EIS_STATE_WAKE,      // 正在执行 BQ 唤醒和初始化。
    SSP_EIS_STATE_DFE_WAIT,  // 已启动激励，等待数字前端滤波稳定。
    SSP_EIS_STATE_DFT_WAIT,  // 已冻结采样窗口，等待 DFT 完成。
    SSP_EIS_STATE_READ_WAIT, // DFT 预计时间已到，但状态寄存器尚未就绪。
    SSP_EIS_STATE_DONE,      // 当前单频或整个扫频完成。
    SSP_EIS_STATE_ERROR,     // 通信、同步、超时或计算异常。
} tSSPEisState_t;

typedef enum
{
    SSP_EIS_BQ_READ_OK = 0,       // SPI 和物理量校验均成功。
    SSP_EIS_BQ_READ_DATA_INVALID, // 帧有效，但采样值不满足合理范围。
    SSP_EIS_BQ_READ_IO_ERROR,     // SPI、帧头、地址或 CRC 失败。
    SSP_EIS_BQ_READ_BUSY,         // EIS/唤醒正在独占 BQ 总线。
} tSSPEisBqReadResult_t;

typedef struct
{
    float32_t frequency_hz; // 测量频率，Hz。
    float32_t real;         // 阻抗实部，Ω。
    float32_t imag;         // 阻抗虚部，Ω。
    float32_t magnitude;    // 阻抗幅值，Ω。
    float32_t phase;        // 阻抗相位，度。
} tSSPEisResult_t;

/* CUD 命令寄存器 0xB0 的取值。上位机先写 0xB1 配置，再向 0xB0
 * 写入一条命令；写 Hook 只保存命令，实际业务由周期服务执行。 */
typedef enum
{
    SSP_EIS_CUD_CMD_NONE = 0,
    SSP_EIS_CUD_CMD_WAKE = 1,
    SSP_EIS_CUD_CMD_SLEEP = 2,
    SSP_EIS_CUD_CMD_START_SINGLE = 3,
    SSP_EIS_CUD_CMD_START_SWEEP = 4,
    SSP_EIS_CUD_CMD_STOP = 5,
    SSP_EIS_CUD_CMD_APPLY_CONFIG = 6,
    SSP_EIS_CUD_CMD_REFRESH_BMS = 7,
    SSP_EIS_CUD_CMD_CLEAR_RESULTS = 8,
    SSP_EIS_CUD_CMD_CHARGE_MOS_ON = 9,
    SSP_EIS_CUD_CMD_CHARGE_MOS_OFF = 10,
    SSP_EIS_CUD_CMD_DISCHARGE_MOS_ON = 11,
    SSP_EIS_CUD_CMD_DISCHARGE_MOS_OFF = 12,
    SSP_EIS_CUD_CMD_SHUTDOWN = 13,
    SSP_EIS_CUD_CMD_FINISH_PLATING_SCAN = 14,
} tSSPEisCudCommand_t;

typedef enum
{
    SSP_EIS_CUD_CMD_STATUS_IDLE = 0,
    SSP_EIS_CUD_CMD_STATUS_PENDING = 1,
    SSP_EIS_CUD_CMD_STATUS_ACCEPTED = 2,
    SSP_EIS_CUD_CMD_STATUS_COMPLETED = 3,
    SSP_EIS_CUD_CMD_STATUS_BUSY = 4,
    SSP_EIS_CUD_CMD_STATUS_NOT_READY = 5,
    SSP_EIS_CUD_CMD_STATUS_INVALID_COMMAND = 6,
    SSP_EIS_CUD_CMD_STATUS_INVALID_PARAMETER = 7,
    SSP_EIS_CUD_CMD_STATUS_FAILED = 8,
    SSP_EIS_CUD_CMD_STATUS_DISABLED = 9,
} tSSPEisCudCommandStatus_t;

typedef enum
{
    SSP_EIS_CUD_ERROR_NONE = 0,
    SSP_EIS_CUD_ERROR_BASELINE_DATA,
    SSP_EIS_CUD_ERROR_BASELINE_READ,
    SSP_EIS_CUD_ERROR_CONFIG,
    SSP_EIS_CUD_ERROR_STATUS_READ,
    SSP_EIS_CUD_ERROR_RESULT_READ,
    SSP_EIS_CUD_ERROR_ZERO_CURRENT,
    SSP_EIS_CUD_ERROR_STOP,
    SSP_EIS_CUD_ERROR_MONITOR_ADC,
    SSP_EIS_CUD_ERROR_TOTAL_TIMEOUT,
    SSP_EIS_CUD_ERROR_DFT_TIMEOUT,
    SSP_EIS_CUD_ERROR_SMART_FREEZE,
    SSP_EIS_CUD_ERROR_DIGITAL_SYNC,
    SSP_EIS_CUD_ERROR_WAKE,
} tSSPEisCudError_t;

#pragma pack(push, 1)
typedef struct
{
    uint8_t cell_count;          // 6~ACTIVECHANNELS。
    uint8_t reserved[3];
    uint32_t frequency_millihz;  // 单频设置，单位 0.001 Hz；0.04 Hz 写 40。
} tSSPEisCudConfig_t;

typedef struct
{
    uint8_t last_command;
    uint8_t command_status;
    uint16_t command_sequence;
    uint8_t eis_state;
    uint8_t run_state;
    uint8_t wake_active;
    uint8_t bq_ready;
    uint8_t digital_sync_stable;
    uint8_t sweep_active;
    uint8_t busy;
    uint8_t cell_count;
    uint8_t active_sweep_index;
    uint8_t sweep_point_count;
    uint8_t latest_result_valid;
    uint8_t charge_allowed;
    uint8_t discharge_allowed;
    uint8_t charge_mos_on;
    uint8_t discharge_mos_on;
    uint8_t charge_mos_requested;
    uint8_t discharge_mos_requested;
    uint32_t configured_frequency_millihz;
    uint32_t active_frequency_millihz;
    uint32_t result_sequence;
    uint32_t tick_ms;
    uint32_t protect_flags;
    uint16_t safety_faults;
    uint16_t reserved;
    uint32_t bq_faults;
} tSSPEisCudStatus_t;

typedef struct
{
    uint32_t tick_ms;
    int32_t current_ma;
    int32_t sense_voltage_uv;
    uint32_t current_raw24;
    int32_t afe_gpio19_ratio_milli_pct;
    int32_t afe_gpio19_temp_millic;
    uint16_t pb1_current_raw12;
    int32_t pb1_current_voltage_uv;
    int32_t pb1_current_ma;
    uint8_t cell_sample_valid;
    uint8_t current_sample_valid;
    uint8_t ntc_sample_valid;          // MCU 电芯 NTC1 样本有效。
    uint8_t afe_gpio19_temp_valid;     // BQ GPIO19 温度值有效。
    uint8_t pb1_current_valid;         // MCU PB1 / I_S 样本有效。
    uint8_t fault_summary;
    uint8_t fault_mem;
    uint8_t fault_sys[6];
    /* V1.1.15: same-sample local NTC display data after the legacy prefix. */
    uint8_t ntc_valid_mask;
    int8_t ntc1_c;
    int8_t ntc2_c;
} tSSPEisCudMonitor_t;

/* 0xB4：当前/最近频点的核心阻抗结果。float 均为 IEEE754 little-endian。 */
typedef struct
{
    uint32_t result_sequence;
    uint32_t frequency_millihz;
    uint16_t valid_cell_mask;
    uint8_t cell_count;
    uint8_t test_index;
    float32_t real[ACTIVECHANNELS];
    float32_t imag[ACTIVECHANNELS];
    float32_t magnitude[ACTIVECHANNELS];
    float32_t phase_deg[ACTIVECHANNELS];
} tSSPEisCudImpedance_t;

/* 0xB5：与 0xB4 同一个频点的电压/电流激励量。 */
typedef struct
{
    uint32_t result_sequence;
    uint32_t frequency_millihz;
    uint16_t valid_cell_mask;
    uint8_t cell_count;
    uint8_t reserved;
    float32_t voltage_real_v[ACTIVECHANNELS];
    float32_t voltage_imag_v[ACTIVECHANNELS];
    float32_t voltage_magnitude_v[ACTIVECHANNELS];
    float32_t current_real_a;
    float32_t current_imag_a;
    float32_t current_magnitude_a[ACTIVECHANNELS];
} tSSPEisCudExcitation_t;

typedef struct
{
    uint32_t error_sequence;
    uint32_t elapsed_ms;
    uint32_t frequency_millihz;
    uint8_t error_code;
    uint8_t failed_state;
    uint8_t diagnostics_valid;
    uint8_t eis_stat;
    uint8_t smart_freeze_stat1;
    uint8_t smart_freeze_stat2;
    uint8_t slot_count;
    uint8_t dfe_ctrl26;
    uint16_t dsr_offset;
    uint8_t dsr_reg;
    uint8_t reserved;
} tSSPEisCudDiagnostic_t;
/* 0xC1: display-only quiet voltages. Never used by protection/SOC. */
typedef struct
{
    uint8_t version;
    uint8_t cell_count;
    uint16_t valid_mask;
    uint16_t seen_mask;
    uint16_t sampled_mask; /* formerly reserved: numeric value from this frame */
    uint32_t sample_tick_ms;
    uint32_t age_ms;
    uint16_t cell_mv[13];
} tSSPEisCellDisplay_t;
#pragma pack(pop)
extern tSSPEisCellDisplay_t gSSP_EIS_CellDisplay;
void SSP_EIS_RefreshCellDisplay(void);

extern volatile uint8_t gSSP_EIS_CudCommand;
extern tSSPEisCudConfig_t gSSP_EIS_CudConfig;
extern tSSPEisCudStatus_t gSSP_EIS_CudStatus;
extern tSSPEisCudMonitor_t gSSP_EIS_CudMonitor;
extern tSSPEisCudImpedance_t gSSP_EIS_CudImpedance;
extern tSSPEisCudExcitation_t gSSP_EIS_CudExcitation;
extern volatile uint8_t gSSP_EIS_CudSweepSelector;
extern tSSPEisCudImpedance_t gSSP_EIS_CudSweepWindow;
extern tSSPEisCudDiagnostic_t gSSP_EIS_CudDiagnostic;

void SSP_EIS_Init(void);           // 初始化软件状态，保持 BQ 休眠。
bool SSP_EIS_ReplayBegin(void);
LP_Point *SSP_EIS_ReplayBuffer(void);
void SSP_EIS_CommandProcess(void); // 旧 ASCII 兼容解析器，当前主程序不再调度。
void SSP_EIS_CUD_CommandWritten(void); // 0xB0 写 Hook：只保存命令，不执行耗时业务。
void SSP_EIS_CUD_CommandProcess(void); // 周期识别并执行已保存的 CUD 命令。
void SSP_EIS_CUD_RefreshSnapshot(void); // CUD 读 Hook：刷新状态/监控快照。
void SSP_EIS_CUD_RefreshSweepWindow(void); // 按 0xB6 选择器生成 0xB7 扫频窗口。
void SSP_EIS_Process(void);        // 10 ms 唤醒/EIS 主状态机。
void SSP_EIS_TelemetryProcess(void);
bool SSP_EIS_StartSweep(void);
bool SSP_EIS_StartSingle(float32_t freq_hz);
bool SSP_EIS_Stop(void);
void SSP_EIS_WakeStack(void);
tSSPEisBqReadResult_t SSP_EIS_ReadBqSample(void);
void SSP_EIS_InvalidateBqCommunication(void);

tSSPEisState_t SSP_EIS_GetState(void);
bool SSP_EIS_IsBqReady(void);
bool SSP_EIS_IsMeasuringExclusive(void); // 为 true 时后台监控不得访问 BQ SPI。
uint8_t SSP_EIS_GetCellCount(void);
uint8_t SSP_EIS_GetSweepPointCount(void);
bool SSP_EIS_GetSweepResult(
    uint8_t frequency_index, uint16_t logical_channel,
    tSSPEisResult_t *result);
bq7982x_dev_t* SSP_EIS_GetDevice(void);

/* Shutdown permits read-only handshake/status requests without resuming tasks.
 * Only a CRC-validated WAKE write releases the business-task pause. */
bool SSP_EIS_IsShutdownPending(void);
void SSP_EIS_ShutdownService(void);
bool SSP_EIS_ShutdownAllowsRequest(uint8_t opcode, uint8_t address,
                                  uint8_t length, uint8_t value);
void SSP_EIS_ShutdownResponseQueued(void);

#endif
