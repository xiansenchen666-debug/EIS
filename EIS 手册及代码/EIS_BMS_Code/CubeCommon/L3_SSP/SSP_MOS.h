#ifndef __SSP_MOS_H__
#define __SSP_MOS_H__

#include <stdint.h>
#include <stdbool.h>

/* MOS 唯一业务控制接口。任何模块需要开关 MOS 都必须经过这里，
 * 不能绕过 BQ/DataCenter/SSP_PROTECT 安全门禁直接写 GPIO。 */
#define SSP_MOS_OUT_STAT_CHARGE_ON       (1u << 0)
#define SSP_MOS_OUT_STAT_DISCHARGE_ON    (1u << 1)

void SSP_MOS_Init(void);
void SSP_MOS_Process(void);
void SSP_MOS_ArmWakeAutoEnable(void);
void SSP_MOS_CancelWakeAutoEnable(void);
void SSP_MOS_ChgControl(uint8_t set); // 请求充电 MOS；打开时会再次安全判断。
void SSP_MOS_DsgControl(uint8_t set); // 请求放电 MOS；打开时会再次安全判断。
void SSP_MOS_SetChargeEnabled(bool enabled);
void SSP_MOS_SetDischargeEnabled(bool enabled);
void SSP_MOS_EmergencyOffFromIsr(void);
bool SSP_MOS_ChargeJudge(void);
bool SSP_MOS_DischargeJudge(void);
bool SSP_MOS_IsChargeOn(void);
bool SSP_MOS_IsDischargeOn(void);

#endif
