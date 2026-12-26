/************************************** (C) Copyright 2022-2025 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            PS_UART_JUDGE.c
 * @brief           UART 多协议路由仲裁机
 * @details         绑定物理 UART, 从 MSP_UART 获取零拷贝接收视图, 再按包头分发至协议栈.
 * @attention       当前路由器每次 Process 对每个 UART 最多分发一帧, 分发后即返回等待下一次调度.
 * @author          zhuyongjun@depower.com.cn
 * @version         V1.00
 * @date            2026-05-13
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#include "PS_UART_JUDGE.h"

#ifdef PS_USED_ROUTE_UART_JUDGE

#include "PS_CUD.h"
#include "PS_RBK.h"
#include "MSP_UART.h"
#include "ProjectConfig.h"
#include "SSP_EIS.h"

#include <string.h>

#define DBG_LEVEL DBG_LOG
#define DBG_SECTION_NAME  "PS_UART_JUDGE"
#include <rtdbg.h>

#define PS_UART_JUDGE_INCOMPLETE_TIMEOUT_MS 100u

typedef struct
{
    uint16_t observed_len;
    uint32_t last_progress_tick;
    bool active;
} tPSUartPendingFrame_t;

static tPSUartPendingFrame_t gsPendingFrame[eMSP_UART_MAX];

static const tPSUartRouteList_t cgPSUartRouteList[] =
{
#ifdef PS_USED_PROTOCOL_CUD
    {PS_CUD_USED_UART, PS_CUD_USED_UART, PS_CUD_PROTOCOL_ADDR, PS_CUD_Init, PS_CUD_DeInit, PS_CUD_Process},
#endif
#ifdef PS_USED_PROTOCOL_RBK
    {PS_RBK_USED_UART, PS_RBK_USED_UART, PS_RBK_PROTOCOL_HEADER, PS_RBK_Init, PS_RBK_DeInit, PS_RBK_BAT_Process},
    {PS_RBK_USED_UART, PS_RBK_MOTOR_UART, PS_RBK_FAN_HEADER, NULL, NULL, PS_RBK_FAN_Process},
    {PS_RBK_MOTOR_UART, PS_RBK_USED_UART, PS_RBK_FAN_HEADER, NULL, NULL, PS_RBK_FAN_Process},
#endif
    {eMSP_UART_MAX, eMSP_UART_MAX, 0, NULL, NULL, NULL},
};

static uint16_t PS_UART_JUDGE_SendPack(void* user_ctx, uint8_t* data, uint16_t len)
{
    tPSUartRouteContext_t* pCtx = (tPSUartRouteContext_t*)user_ctx;
    uint16_t queued = MSP_UART_SendPack_Atomic(pCtx->TxUart, data, len);
    /* Only a complete successful B2 response may end the Shutdown handshake. */
    if ((queued == len) && (pCtx->TxUart == eMSP_UART_COMM) &&
        (len == (6u + sizeof(gSSP_EIS_CudStatus))) &&
        (data[0] == PS_CUD_PROTOCOL_ADDR) && (data[2] == 0xB2u) &&
        (data[3] == sizeof(gSSP_EIS_CudStatus)) &&
        (data[4] == SSP_EIS_CUD_CMD_SHUTDOWN) &&
        (data[5] == SSP_EIS_CUD_CMD_STATUS_COMPLETED))
    {
        SSP_EIS_ShutdownResponseQueued();
    }
    return queued;
}

static uint16_t PS_UART_JUDGE_EnqueueData(void* user_ctx, uint8_t* data, uint16_t len)
{
    tPSUartRouteContext_t* pCtx = (tPSUartRouteContext_t*)user_ctx;
    return MSP_UART_Sendpack_EnqueueData(pCtx->TxUart, data, len);
}

static void PS_UART_JUDGE_StartTx(void* user_ctx)
{
    tPSUartRouteContext_t* pCtx = (tPSUartRouteContext_t*)user_ctx;
    MSP_UART_StartTx(pCtx->TxUart);
}

static void PS_UART_JUDGE_RxCommit(void* user_ctx, uint16_t len)
{
    tPSUartRouteContext_t* pCtx = (tPSUartRouteContext_t*)user_ctx;

    if (pCtx->HasCommitted)
    {
        return;
    }

    MSP_UART_RX_Commit(pCtx->RxUart, (uint16_t)(pCtx->BaseOffset + len));
    pCtx->HasCommitted = true;
}

/**
 * @brief   处理指定 UART 的协议分发.
 */
static void PS_UART_JUDGE_ProcessOne(eMSP_UART_ENUM uart)
{
    uint8_t* ptr1;
    uint8_t* ptr2;
    uint16_t len1;
    uint16_t len2;
    uint16_t total;
    uint8_t head;
    uint8_t i;
    bool routed = false;
    tPS_RxView_t src_view;

    if (!MSP_UART_GetPack(uart, &ptr1, &len1, &ptr2, &len2, 2))
    {
        return;
    }

    src_view.ptr1 = ptr1;
    src_view.len1 = len1;
    src_view.ptr2 = ptr2;
    src_view.len2 = len2;
    total = PS_RxView_GetTotalLen(&src_view);
    head = PS_RxView_ReadByte(&src_view, 0);
    if (SSP_EIS_IsShutdownPending() &&
        ((uart != eMSP_UART_COMM) || (head != PS_CUD_PROTOCOL_ADDR)))
    {
        MSP_UART_RX_Commit(uart, 1u);
        gsPendingFrame[uart].active = false;
        return;
    }

    for (i = 0; cgPSUartRouteList[i].Process != NULL; i++)
    {
        tPSUartRouteContext_t route_ctx;
        tPS_Service_t service;
        tPS_ProtocolInput_t input;

        if ((cgPSUartRouteList[i].Uart != uart) ||
            (cgPSUartRouteList[i].Header != head))
        {
            continue;
        }

        routed = true;
        route_ctx.RxUart = uart;
        route_ctx.TxUart = cgPSUartRouteList[i].TxUart;
        route_ctx.BaseOffset = 0;
        route_ctx.HasCommitted = false;

        service.user_ctx = &route_ctx;
        service.SendPack = PS_UART_JUDGE_SendPack;
        service.EnqueueData = PS_UART_JUDGE_EnqueueData;
        service.StartTx = PS_UART_JUDGE_StartTx;
        service.RxCommit = PS_UART_JUDGE_RxCommit;

        input.pRxView = &src_view;
        input.pService = &service;
        cgPSUartRouteList[i].Process(&input);

        if (route_ctx.HasCommitted)
        {
            gsPendingFrame[uart].active = false;
        }
        else if ((!gsPendingFrame[uart].active) ||
                 (gsPendingFrame[uart].observed_len != total))
        {
            gsPendingFrame[uart].active = true;
            gsPendingFrame[uart].observed_len = total;
            gsPendingFrame[uart].last_progress_tick = gTickMs;
        }
        else if ((uint32_t)(gTickMs - gsPendingFrame[uart].last_progress_tick) >=
                 PS_UART_JUDGE_INCOMPLETE_TIMEOUT_MS)
        {
            /* A truncated binary frame must not block this UART forever. */
            MSP_UART_RX_Commit(uart, 1);
            gsPendingFrame[uart].active = false;
        }
        break;
    }

    if (!routed)
    {
        gsPendingFrame[uart].active = false;
        /* 当前 COMM UART 只接受表驱动 CUD。丢弃非 0x90 数据，避免旧 ASCII
         * 半帧长期占住 DMA 环形缓冲区并阻塞后续合法 CUD 帧。 */
        MSP_UART_RX_Commit(uart, 1);
    }
}

/**
 * @brief   初始化 UART 路由器及其挂载的协议.
 */
void PS_UART_JUDGE_Init(void)
{
    uint8_t i;

    memset(gsPendingFrame, 0, sizeof(gsPendingFrame));

    for (i = 0; cgPSUartRouteList[i].Process != NULL; i++)
    {
        bool need_uart_init = true;
        uint8_t j;

        if (cgPSUartRouteList[i].Init != NULL)
        {
            cgPSUartRouteList[i].Init();
        }

        for (j = 0; j < i; j++)
        {
            if (cgPSUartRouteList[j].Uart == cgPSUartRouteList[i].Uart)
            {
                need_uart_init = false;
                break;
            }
        }

        if (need_uart_init)
        {
            MSP_UART_Init(cgPSUartRouteList[i].Uart);
        }
    }
}

/**
 * @brief   反初始化 UART 路由器及其挂载的协议.
 */
void PS_UART_JUDGE_DeInit(void)
{
    uint8_t i;

    memset(gsPendingFrame, 0, sizeof(gsPendingFrame));

    for (i = 0; cgPSUartRouteList[i].Process != NULL; i++)
    {
        if (cgPSUartRouteList[i].DeInit != NULL)
        {
            cgPSUartRouteList[i].DeInit();
        }
    }

    for (i = 0; cgPSUartRouteList[i].Process != NULL; i++)
    {
        bool need_uart_deinit = true;
        uint8_t j;

        for (j = 0; j < i; j++)
        {
            if (cgPSUartRouteList[j].Uart == cgPSUartRouteList[i].Uart)
            {
                need_uart_deinit = false;
                break;
            }
        }

        if (need_uart_deinit)
        {
            MSP_UART_DeInit(cgPSUartRouteList[i].Uart);
        }
    }
}

/**
 * @brief   UART 路由轮询入口.
 */
void PS_UART_JUDGE_Process(void)
{
    uint8_t i;

    for (i = 0; cgPSUartRouteList[i].Process != NULL; i++)
    {
        bool already_processed = false;
        uint8_t j;

        for (j = 0; j < i; j++)
        {
            if (cgPSUartRouteList[j].Uart == cgPSUartRouteList[i].Uart)
            {
                already_processed = true;
                break;
            }
        }

        if (!already_processed)
        {
            PS_UART_JUDGE_ProcessOne(cgPSUartRouteList[i].Uart);
        }
    }
}

#endif
