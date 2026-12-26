/************************************** (C) Copyright 2022-2026 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            PS_RBK.h
 * @brief           Roborock 主机-电池协议栈定义
 * @details         协议解析、命令映射、未实现功能预留接口.
 * @attention       协议栈调用 RxCommit 后, 不得继续访问输入视图数据.
 * @author          zhuyongjun@depower.com.cn
 * @version         V1.00
 * @date            2026-05-13
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
#ifndef __PS_RBK_H__
#define __PS_RBK_H__

#include "PS_DEF.h"
#include "PS_UART_JUDGE.h"
#include <stdbool.h>
#include <stdint.h>

#ifdef PS_USED_PROTOCOL_RBK

/**
 * @brief   Roborock 命令访问类型.
 */
typedef enum
{
    PS_RBK_CMD_ReadOnly = 0,
    PS_RBK_CMD_WriteOnly,
    PS_RBK_CMD_ReadWrite,
    PS_RBK_CMD_Disabled,
} ePS_RBK_CmdMode_t;

#pragma pack(1)
/**
 * @brief   Roborock 设备信息(命令0x01)响应结构.
 */
typedef struct
{
    uint8_t ret;
    uint8_t product_id[20];
    uint16_t app_ver;
    uint16_t test_ver;
    uint16_t hard_ver;
    uint16_t app_crc;
    uint8_t factory[5];
    uint8_t product_model[5];
} tPS_RBK_DeviceInfo_t;

/**
 * @brief   Roborock 动态信息(命令0x11)响应结构.
 */
typedef struct
{
    uint8_t report_type;
    uint16_t cell_volt[7];
    int32_t curr;
    int8_t temp[2];
    uint16_t charger_volt;
    uint8_t soc;
    uint16_t cap;
    uint8_t sys_sta;
    uint8_t ext_sig;
    uint8_t mos_sta;
    uint32_t except_flag[2];
} tPS_RBK_DynamicInfo_t;

/**
 * @brief   Roborock 命令映射定义.
 */
typedef struct
{
    uint8_t cmd;
    ePS_RBK_CmdMode_t mode;
    uint8_t* pData;
    uint8_t max_len;
    bool enabled;
    void (*pWbefore)(void);
    void (*pWafter)(void);
    void (*pRbefore)(void);
    void (*pRafter)(void);
} tPS_RBK_CmdReg_t;
#pragma pack()

extern tPS_RBK_DeviceInfo_t gPS_RBK_DeviceInfo;
extern tPS_RBK_DynamicInfo_t gPS_RBK_DynamicInfo;

extern uint8_t gPS_RBK_FanEnCmd;
extern uint8_t gPS_RBK_Led41Buf[48];
extern uint8_t gPS_RBK_Led41Len;
extern uint8_t gPS_RBK_Led42Buf[48];
extern uint8_t gPS_RBK_Led42Len;
extern uint8_t gPS_RBK_Led43Buf[48];
extern uint8_t gPS_RBK_Led43Len;

extern const tPS_RBK_CmdReg_t gPS_RBK_CmdRegList[];

extern void PS_RBK_Init(void);
extern void PS_RBK_DeInit(void);
extern void PS_RBK_BAT_Process(const tPS_ProtocolInput_t* pInput);
extern void PS_RBK_FAN_Process(const tPS_ProtocolInput_t* pInput);

/**
 * @brief   主动告警上报触发预留接口(暂未实现).
 */
extern void PS_RBK_ReportTrigger(void);

/**
 * @brief   主动告警上报周期处理预留接口(暂未实现).
 */
extern void PS_RBK_ReportTick50ms(void);

#endif

#endif
