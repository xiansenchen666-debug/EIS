#ifndef __SSP_BQ7982X_MONITOR_H__
#define __SSP_BQ7982X_MONITOR_H__

#include <stdint.h>
#include <stdbool.h>

/* BQ 空闲期后台轮询器。必须由 SSP_EIS 提供在线设备和 SPI 使用许可；
 * EIS 独占期间普通轮询暂停，故障快照由 EIS 状态机串行调用。 */
void SSP_BQ7982X_MONITOR_Init(void);    // 清状态并使尚未采集的数据失效。
void SSP_BQ7982X_MONITOR_Process(void); // 每次读取电流，并执行一个慢速监控项目。
/* Complete a paused voltage sample at its deadline; idle calls do no SPI. */
void SSP_BQ7982X_MONITOR_QuietSampleProcess(void);

// 最近一次成功轮询结果的只读访问接口。
uint32_t SSP_BQ7982X_MONITOR_GetFaultFlags(void);
uint16_t SSP_BQ7982X_MONITOR_GetBalStatus(void);
int16_t SSP_BQ7982X_MONITOR_GetBalRemainSec(void);
float SSP_BQ7982X_MONITOR_GetCsVoltageMv(void);

/* 只读并提交完整 BQ 故障快照。调用者必须已经取得 BQ SPI 调度权；
 * 失败只撤销故障样本有效性，由安全门禁关闭 MOS。 */
bool SSP_BQ7982X_MONITOR_ReadFaultSnapshot(bool invalidate_on_failure);

// 需要 BQ 在线且总线空闲的控制接口；失败会撤销 BQ 通信有效状态。
bool SSP_BQ7982X_MONITOR_PauseBalancing(void);
bool SSP_BQ7982X_MONITOR_ResumeBalancing(void);
bool SSP_BQ7982X_MONITOR_SetGpio20(uint8_t high);

#endif
