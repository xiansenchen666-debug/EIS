/************************************** (C) Copyright 2022-2025 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            PS_CUD.h
 * @brief           Depower UART 协议栈定义
 * @details         协议引擎与 CUD 专有寄存器/错误码类型定义.
 * @attention       协议栈若完成核销, 后续不得访问原始接收视图中的数据.
 * @author          zhuyongjun@depower.com.cn
 * @version         V1.00
 * @date            2026-05-13
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
#ifndef __PS_CUD_H__
#define __PS_CUD_H__

#include "PS_DEF.h"
#include "PS_UART_JUDGE.h"

#ifdef PS_USED_PROTOCOL_CUD

/**
 * @brief   CUD 协议读写类型定义.
 */
typedef enum
{
    PS_CUD_COMM_ReadOnly  = 0x03,
    PS_CUD_COMM_WriteOnly = 0x10,
    PS_CUD_COMM_ReadWrite = 0x17,
    PS_CUD_COMM_Error     = 0x90,
    PS_CUD_COMM_NULL      = 0xFF,
} ePS_CUD_CommRW_t;

/**
 * @brief   CUD 协议错误码定义.
 */
typedef enum
{
    PS_CUD_COMM_ERR_ILLEGAL_FUNC      = 0x01,
    PS_CUD_COMM_ERR_ILLEGAL_DATA_ADDR = 0x02,
    PS_CUD_COMM_ERR_ILLEGAL_DATA_VAL  = 0x03,
    PS_CUD_COMM_ERR_SLAVE_FAILURE     = 0x04,
    PS_CUD_COMM_ERR_SLAVE_BUSY        = 0x06,
    PS_CUD_COMM_ERR_GATEWAY_PATH      = 0x10,
    PS_CUD_COMM_ERR_GATEWAY_TARGET    = 0x11,
    PS_CUD_COMM_ERR_CRC               = 0x13,
    PS_CUD_COMM_ERR_DATA_LEN          = 0x14,
} ePS_CUD_CommErrCode_t;

#pragma pack(1)
/**
 * @brief   CUD 协议寄存器映射表.
 */
typedef struct
{
    uint8_t regnum;
    ePS_CUD_CommRW_t rw;
    uint8_t* regpointer;
    uint8_t reglen;
} tPS_CUD_RegRegister_t;

/**
 * @brief   CUD 协议寄存器 Hook 表.
 */
typedef struct
{
    uint8_t regnum;
    void (*pWbefore)(void);
    void (*pWafter)(void);
    void (*pRbefore)(void);
    void (*pRafter)(void);
} tPS_CUD_RegHook_t;
#pragma pack()

extern const tPS_CUD_RegRegister_t gPS_CUD_RegRegister[];
extern const tPS_CUD_RegHook_t gPS_CUD_RegHookRegister[];

extern void PS_CUD_Init(void);
extern void PS_CUD_DeInit(void);
extern void PS_CUD_Process(const tPS_ProtocolInput_t* pInput);

#endif

#endif
