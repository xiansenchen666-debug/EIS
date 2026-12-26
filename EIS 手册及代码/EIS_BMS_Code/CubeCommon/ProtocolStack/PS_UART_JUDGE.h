/************************************** (C) Copyright 2022-2025 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            PS_UART_JUDGE.h
 * @brief           UART 多协议路由仲裁机
 * @details         负责从 MSP_UART 取得零拷贝输入, 按协议头分发到具体协议栈.
 * @attention       协议栈通过回调执行核销后, 原始接收视图立即失效.
 * @author          zhuyongjun@depower.com.cn
 * @version         V1.00
 * @date            2026-05-13
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
#ifndef __PS_UART_JUDGE_H__
#define __PS_UART_JUDGE_H__

#include "PS_DEF.h"
#include <stdbool.h>
#include <stdint.h>

/**
 * @brief   协议接收视图.
 * @note    ptr1/ptr2 指向底层 ringbuf 导出的零拷贝视图, 可能存在物理回绕.
 */
typedef struct
{
    uint8_t* ptr1;
    uint16_t len1;
    uint8_t* ptr2;
    uint16_t len2;
} tPS_RxView_t;

/**
 * @brief   协议栈回调接口.
 * @note    协议栈只允许通过这些回调与路由层交互.
 */
typedef struct
{
    void* user_ctx;
    uint16_t (*SendPack)(void* user_ctx, uint8_t* data, uint16_t len);
    uint16_t (*EnqueueData)(void* user_ctx, uint8_t* data, uint16_t len);
    void (*StartTx)(void* user_ctx);
    void (*RxCommit)(void* user_ctx, uint16_t len);
} tPS_Service_t;

/**
 * @brief   路由层交给协议栈的输入结构.
 */
typedef struct
{
    const tPS_RxView_t* pRxView;
    const tPS_Service_t* pService;
} tPS_ProtocolInput_t;

/**
 * @brief   获取零拷贝视图总长度.
 */
static inline uint16_t PS_RxView_GetTotalLen(const tPS_RxView_t* pRxView)
{
    return (uint16_t)(pRxView->len1 + pRxView->len2);
}

/**
 * @brief   按偏移读取零拷贝视图中的单字节.
 * @param   pRxView  接收视图
 * @param   offset   相对当前协议输入视图起点的偏移
 * @return  读取到的字节, 越界返回0
 */
static inline uint8_t PS_RxView_ReadByte(const tPS_RxView_t* pRxView, uint16_t offset)
{
    if (offset < pRxView->len1)
    {
        return pRxView->ptr1[offset];
    }

    offset = (uint16_t)(offset - pRxView->len1);
    if ((pRxView->ptr2 != NULL) && (offset < pRxView->len2))
    {
        return pRxView->ptr2[offset];
    }

    return 0;
}

#ifdef PS_USED_ROUTE_UART_JUDGE
typedef struct
{
    eMSP_UART_ENUM Uart;
    eMSP_UART_ENUM TxUart;
    uint8_t Header;
    void (*Init)(void);
    void (*DeInit)(void);
    void (*Process)(const tPS_ProtocolInput_t* pInput);
} tPSUartRouteList_t;

typedef struct
{
    eMSP_UART_ENUM RxUart;
    eMSP_UART_ENUM TxUart;
    uint16_t BaseOffset;
    bool HasCommitted;
} tPSUartRouteContext_t;

extern void PS_UART_JUDGE_Init(void);
extern void PS_UART_JUDGE_DeInit(void);
extern void PS_UART_JUDGE_Process(void);

#endif

#endif
