#ifndef __SSP_PROTECT_H__
#define __SSP_PROTECT_H__

#include <stdint.h>
#include <stdbool.h>

/* BQ/DataCenter 安全数据的保护仲裁层。只产生保护 bit 和 MOS 许可，
 * 不直接操作 MOS GPIO。 */
void SSP_PROTECT_Init(void);    // 清锁存并以禁止充放电状态启动。
void SSP_PROTECT_Process(void); // 周期执行阈值、迟滞、延时和许可计算。
void SSP_PROTECT_ShortOcIsr(void);
void SSP_PROTECT_CudConfigWriteBegin(void);
void SSP_PROTECT_CudConfigWriteComplete(void);
uint32_t SSP_PROTECT_GetFlags(void);
bool SSP_PROTECT_IsChargeAllowed(void);
bool SSP_PROTECT_IsDischargeAllowed(void);
bool SSP_PROTECT_GetFlag(uint8_t bit);

extern int32_t gSSP_PROTECT_ChargeCurrentMa; // 统一为正值的充电方向电流，mA。
extern int32_t gSSP_PROTECT_DischargeCurrentMa; // 统一为正值的放电方向电流，mA。
extern int32_t gSSP_PROTECT_AbsoluteCurrentMa; // 电流绝对值，供过流恢复条件使用。
extern volatile int32_t gSSP_PROTECT_ShortActive; // PB2/SHORT_OC 低电平有效，内部归一化为 1。
extern int32_t gSSP_PROTECT_HardwareOverTemp2Active; // PB8 高电平有效。

#define SSP_PROTECT_CUD_CONFIG_VERSION         (2u)
#define SSP_PROTECT_CUD_CONFIG_COUNT           (11u)

typedef enum
{
    SSP_PROTECT_CUD_UNIT_MV = 1,
    SSP_PROTECT_CUD_UNIT_MA,
    SSP_PROTECT_CUD_UNIT_C,
    SSP_PROTECT_CUD_UNIT_DIGITAL,
} tSSPProtectCudUnit_t;

typedef enum
{
    SSP_PROTECT_CUD_ACTION_CHARGE = 1,
    SSP_PROTECT_CUD_ACTION_DISCHARGE = 2,
    SSP_PROTECT_CUD_ACTION_BOTH = 3,
} tSSPProtectCudAction_t;

#define SSP_PROTECT_CUD_FLAG_ALT_RELEASE       (1u << 0)
#define SSP_PROTECT_CUD_FLAG_ALT_IMMEDIATE     (1u << 1)
#define SSP_PROTECT_CUD_FLAG_ALT_CHARGE        (1u << 2)
#define SSP_PROTECT_CUD_FLAG_ALT_DISCHARGE     (1u << 3)
/* Physical input polarity for host display; digital protection values are normalized to 1 = active. */
#define SSP_PROTECT_CUD_FLAG_ACTIVE_LOW         (1u << 4)
#define SSP_PROTECT_CUD_FLAG_TRIGGER_LOW        (1u << 5)
#define SSP_PROTECT_CUD_FLAG_MONITOR_ONLY       (1u << 6)

#pragma pack(push, 1)
typedef struct
{
    uint8_t bit;
    uint8_t unit;
    uint8_t action;
    uint8_t flags;
    int32_t set_threshold;
    uint16_t set_delay_ms;
    int32_t release_threshold;
    uint16_t release_delay_ms;
    int32_t alternative_release_threshold;
    uint8_t alternative_release_unit;
} tSSPProtectCudItem_t;

typedef struct
{
    uint8_t version;
    uint8_t count;
    uint16_t reserved;
    tSSPProtectCudItem_t item[SSP_PROTECT_CUD_CONFIG_COUNT];
} tSSPProtectCudConfig_t;
#pragma pack(pop)

extern tSSPProtectCudConfig_t gSSP_PROTECT_CudConfig;

#endif
