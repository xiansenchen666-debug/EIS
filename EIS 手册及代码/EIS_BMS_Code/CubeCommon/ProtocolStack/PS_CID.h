/************************************** (C) Copyright 2022-2025 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            PS_CID.h
 * @brief           Depower IIC 从机协议栈定义
 * @details         CID(COMM IIC DEPOWER) 与 CUD 共享点位语义, 但传输层为 I2C slave register-style.
 * @attention       协议由 MSP_SI2C 的读前填充/写完收包回调驱动, 不提供轮询 Process.
 * @author          zhuyongjun@depower.com.cn
 * @version         V1.00
 * @date            2026-05-14
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
#ifndef __PS_CID_H__
#define __PS_CID_H__

#include "PS_DEF.h"
#include <stdbool.h>
#include <stdint.h>

#ifdef PS_USED_PROTOCOL_CID

#ifndef MSP_USED_MODULE_SI2C
#error "PS_CID requires MSP_USED_MODULE_SI2C."
#endif

/**
 * @brief   CID 协议读写权限定义.
 */
typedef enum
{
    PS_CID_COMM_ReadOnly  = 0x03,
    PS_CID_COMM_WriteOnly = 0x10,
    PS_CID_COMM_ReadWrite = 0x17,
    PS_CID_COMM_NULL      = 0xFF,
} ePS_CID_CommRW_t;

#pragma pack(1)
/**
 * @brief   CID 协议寄存器映射表.
 */
typedef struct
{
    uint8_t regnum;
    ePS_CID_CommRW_t rw;
    uint8_t* regpointer;
    uint8_t reglen;
} tPS_CID_RegRegister_t;

/**
 * @brief   CID 协议寄存器 Hook 表.
 */
typedef struct
{
    uint8_t regnum;
    void (*pWbefore)(void);
    void (*pWafter)(void);
    void (*pRbefore)(void);
    void (*pRafter)(void);
} tPS_CID_RegHook_t;
#pragma pack()

extern const tPS_CID_RegRegister_t gPS_CID_RegRegister[];
extern const tPS_CID_RegHook_t gPS_CID_RegHookRegister[];

extern void PS_CID_Init(void);
extern void PS_CID_DeInit(void);
extern bool PS_CID_StateGet(void);

#endif

#endif
