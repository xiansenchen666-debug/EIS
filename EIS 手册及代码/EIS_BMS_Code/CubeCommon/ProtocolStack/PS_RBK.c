/************************************** (C) Copyright 2022-2026 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            PS_RBK.c
 * @brief           Roborock 主机-电池协议栈
 * @details         兼容BB66主机协议与AA...55风机透传帧.
 * @author          zhuyongjun@depower.com.cn
 * @version         V1.00
 * @date            2026-05-13
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#include "PS_RBK.h"

#ifdef PS_USED_PROTOCOL_RBK

#include "MSP_UART.h"
#include <string.h>

#define DBG_LEVEL DBG_LOG
#define DBG_SECTION_NAME  "PS_RBK"
#include <rtdbg.h>

#define PS_RBK_HEAD_BAT_0         ((uint8_t)PS_RBK_PROTOCOL_HEADER)
#define PS_RBK_HEAD_BAT_1         0x66u
#define PS_RBK_HEAD_FAN_0         ((uint8_t)PS_RBK_FAN_HEADER)
#define PS_RBK_TAIL_FAN_0         0x55u
#define PS_RBK_ADDR_HOST          0xC5u
#define PS_RBK_ADDR_BMS           0x33u
#define PS_RBK_FRAME_MIN_LEN      6u
#define PS_RBK_TX_BUF_SIZE        80u

static bool gsPSRBKReportPending = false;
static uint8_t gsPSRBKReportRetryCnt = 0;
static uint8_t gsPSRBKLedLastCmd = 0;

/**
 * @brief   CRC8(X8+X2+X+1, init=0xFF).
 */
static uint8_t PS_RBK_CalcCRC8(const uint8_t* pData, uint8_t len)
{
    uint8_t i;
    uint8_t j;
    uint8_t chkSum = 0xFF;

    for (i = 0; i < len; i++)
    {
        chkSum ^= pData[i];
        for (j = 0; j < 8; j++)
        {
            if ((chkSum & 0x80u) == 0u)
            {
                chkSum <<= 1;
            }
            else
            {
                chkSum = (uint8_t)((chkSum << 1) ^ 0x07u);
            }
        }
    }

    return chkSum;
}

/**
 * @brief   依据偏移读取指定字节.
 */
static uint8_t PS_RBK_ReadByte(const tPS_RxView_t* pRxView, uint16_t offset)
{
    return PS_RxView_ReadByte(pRxView, offset);
}

/**
 * @brief   在命令映射表中查找命令项.
 */
static const tPS_RBK_CmdReg_t* PS_RBK_FindCmdReg(uint8_t cmd)
{
    uint8_t i;

    for (i = 0; ; i++)
    {
        if (gPS_RBK_CmdRegList[i].mode == PS_RBK_CMD_Disabled)
        {
            break;
        }

        if (gPS_RBK_CmdRegList[i].cmd == cmd)
        {
            return &gPS_RBK_CmdRegList[i];
        }
    }

    return NULL;
}

/**
 * @brief   发送连续帧.
 */
static void PS_RBK_SendFrame(const tPS_Service_t* pService, const uint8_t* pData, uint16_t len)
{
    if ((pService == NULL) || (pService->SendPack == NULL) || (pData == NULL) || (len == 0))
    {
        return;
    }

    (void)pService->SendPack(pService->user_ctx, (uint8_t*)pData, len);
}

/**
 * @brief   构建并发送协议应答.
 */
static void PS_RBK_SendResponse(const tPS_Service_t* pService, uint8_t cmd, const uint8_t* pPayload, uint8_t payloadLen)
{
    uint8_t txBuf[PS_RBK_TX_BUF_SIZE];
    uint16_t frameLen = (uint16_t)(payloadLen + PS_RBK_FRAME_MIN_LEN);

    if (frameLen > PS_RBK_TX_BUF_SIZE)
    {
        return;
    }

    txBuf[0] = PS_RBK_HEAD_BAT_0;
    txBuf[1] = PS_RBK_HEAD_BAT_1;
    txBuf[2] = PS_RBK_ADDR_BMS;
    txBuf[3] = cmd;
    txBuf[4] = payloadLen;

    if ((payloadLen > 0u) && (pPayload != NULL))
    {
        memcpy(&txBuf[5], pPayload, payloadLen);
    }

    txBuf[5 + payloadLen] = PS_RBK_CalcCRC8(txBuf, (uint8_t)(5 + payloadLen));
    PS_RBK_SendFrame(pService, txBuf, frameLen);
}

/**
 * @brief   处理AA...55透传帧.
 * @return  返回本次消费长度.
 */
static uint16_t PS_RBK_ProcessFanPass(const tPS_ProtocolInput_t* pInput)
{
    const tPS_RxView_t* pRxView = pInput->pRxView;
    const tPSUartRouteContext_t* pCtx = (const tPSUartRouteContext_t*)pInput->pService->user_ctx;
    uint16_t total = PS_RxView_GetTotalLen(pRxView);
    uint16_t i;
    uint8_t frameBuf[MSP_UART_BUFSIZE];
    uint16_t frameLen;

    /* The tail may arrive in a later DMA snapshot. Keep the header and let
     * the router's bounded incomplete-frame timeout handle a genuinely stuck
     * frame instead of consuming the first byte prematurely. */
    for (i = 1; i < total; i++)
    {
        if (PS_RBK_ReadByte(pRxView, i) == PS_RBK_TAIL_FAN_0)
        {
            break;
        }
    }

    if (i >= total)
    {
        return 0;
    }

    frameLen = (uint16_t)(i + 1);
    if (frameLen > MSP_UART_BUFSIZE)
    {
        return 1;
    }

    for (i = 0; i < frameLen; i++)
    {
        frameBuf[i] = PS_RBK_ReadByte(pRxView, i);
    }

    if ((pCtx != NULL) && (pCtx->RxUart == PS_RBK_USED_UART))
    {
        /* A pass-through frame must be queued as one unit.  A partial write
         * would corrupt the downstream protocol and the router would already
         * have consumed the source frame. */
        if (MSP_UART_SendPack_Atomic(PS_RBK_MOTOR_UART, frameBuf, frameLen) != frameLen)
        {
            return 0;
        }
    }
    else if ((pCtx != NULL) && (pCtx->RxUart == PS_RBK_MOTOR_UART))
    {
        if (MSP_UART_SendPack_Atomic(PS_RBK_USED_UART, frameBuf, frameLen) != frameLen)
        {
            return 0;
        }
    }
    else if ((pInput->pService->SendPack == NULL) ||
             (pInput->pService->SendPack(pInput->pService->user_ctx, frameBuf, frameLen) != frameLen))
    {
        return 0;
    }

    return frameLen;
}

/**
 * @brief   处理BB66主机协议帧.
 * @return  返回本次消费长度.
 */
static uint16_t PS_RBK_ProcessMainFrame(const tPS_ProtocolInput_t* pInput)
{
    const tPS_RxView_t* pRxView = pInput->pRxView;
    const tPS_Service_t* pService = pInput->pService;
    const tPS_RBK_CmdReg_t* pReg;
    uint16_t total;
    uint8_t cmd;
    uint8_t dataLen;
    uint16_t frameLen;
    uint8_t i;
    uint8_t rxCrc;
    uint8_t calcCrc;

    total = PS_RxView_GetTotalLen(pRxView);
    if (total < PS_RBK_FRAME_MIN_LEN)
    {
        /* A valid frame can be split at any byte boundary. */
        return 0;
    }

    if ((PS_RBK_ReadByte(pRxView, 1) != PS_RBK_HEAD_BAT_1) ||
        (PS_RBK_ReadByte(pRxView, 2) != PS_RBK_ADDR_HOST))
    {
        return 1;
    }

    cmd = PS_RBK_ReadByte(pRxView, 3);
    dataLen = PS_RBK_ReadByte(pRxView, 4);
    frameLen = (uint16_t)(dataLen + PS_RBK_FRAME_MIN_LEN);

    if (frameLen > total)
    {
        /* Wait for the remainder; the router will discard one byte only
         * after its bounded incomplete-frame timeout expires. */
        return 0;
    }

    rxCrc = PS_RBK_ReadByte(pRxView, (uint16_t)(frameLen - 1));
    /* 采用连续缓存方式重算CRC8，避免跨段视图下逐字节算法偏差。 */
    {
        uint8_t crcBuf[MSP_UART_BUFSIZE];
        if (frameLen > MSP_UART_BUFSIZE)
        {
            return 1;
        }

        for (i = 0; i < (uint8_t)(frameLen - 1); i++)
        {
            crcBuf[i] = PS_RBK_ReadByte(pRxView, i);
        }

        calcCrc = PS_RBK_CalcCRC8(crcBuf, (uint8_t)(frameLen - 1));
    }

    if (rxCrc != calcCrc)
    {
        return 1;
    }

    if ((cmd == 0x11u) && (dataLen == 1u) && (PS_RBK_ReadByte(pRxView, 5) == 0x00u))
    {
        gsPSRBKReportPending = false;
        gsPSRBKReportRetryCnt = 0;
        return frameLen;
    }

    pReg = PS_RBK_FindCmdReg(cmd);
    if ((pReg == NULL) || (!pReg->enabled))
    {
        return frameLen;
    }

    if (dataLen > pReg->max_len)
    {
        return frameLen;
    }

    if ((pReg->mode == PS_RBK_CMD_WriteOnly) || (pReg->mode == PS_RBK_CMD_ReadWrite))
    {
        if (pReg->pWbefore != NULL)
        {
            pReg->pWbefore();
        }

        if ((pReg->pData != NULL) && (dataLen > 0))
        {
            for (i = 0; i < dataLen; i++)
            {
                pReg->pData[i] = PS_RBK_ReadByte(pRxView, (uint16_t)(5 + i));
            }
        }

        if (cmd == 0x41u)
        {
            gPS_RBK_Led41Len = dataLen;
            gsPSRBKLedLastCmd = cmd;
        }
        else if (cmd == 0x42u)
        {
            gPS_RBK_Led42Len = dataLen;
            gsPSRBKLedLastCmd = cmd;
        }
        else if (cmd == 0x43u)
        {
            gPS_RBK_Led43Len = dataLen;
            gsPSRBKLedLastCmd = cmd;
        }

        if (pReg->pWafter != NULL)
        {
            pReg->pWafter();
        }
    }

    if ((pReg->mode == PS_RBK_CMD_ReadOnly) || (pReg->mode == PS_RBK_CMD_ReadWrite))
    {
        uint8_t outLen = pReg->max_len;
        const uint8_t* pOut = pReg->pData;

        if (pReg->pRbefore != NULL)
        {
            pReg->pRbefore();
        }

        if (pReg->mode == PS_RBK_CMD_ReadWrite)
        {
            outLen = dataLen;
            pOut = NULL;
        }

        if (pReg->mode == PS_RBK_CMD_ReadWrite)
        {
            uint8_t echoBuf[48];
            if (outLen > sizeof(echoBuf))
            {
                outLen = sizeof(echoBuf);
            }
            for (i = 0; i < outLen; i++)
            {
                echoBuf[i] = PS_RBK_ReadByte(pRxView, (uint16_t)(5 + i));
            }
            PS_RBK_SendResponse(pService, cmd, echoBuf, outLen);
        }
        else
        {
            PS_RBK_SendResponse(pService, cmd, pOut, outLen);
        }

        if (pReg->pRafter != NULL)
        {
            pReg->pRafter();
        }
    }
    else
    {
        uint8_t outLen = 0;
        if ((cmd == 0x22u) && (dataLen > 0u))
        {
            uint8_t echoData = PS_RBK_ReadByte(pRxView, 5);
            outLen = 1;
            PS_RBK_SendResponse(pService, cmd, &echoData, outLen);
        }
        else
        {
            PS_RBK_SendResponse(pService, cmd, NULL, outLen);
        }
    }

    return frameLen;
}

void PS_RBK_Init(void)
{
    gsPSRBKReportPending = false;
    gsPSRBKReportRetryCnt = 0;
    gsPSRBKLedLastCmd = 0;
    gPS_RBK_Led41Len = 0;
    gPS_RBK_Led42Len = 0;
    gPS_RBK_Led43Len = 0;
}

void PS_RBK_DeInit(void)
{
    gsPSRBKReportPending = false;
    gsPSRBKReportRetryCnt = 0;
    gsPSRBKLedLastCmd = 0;
}

void PS_RBK_BAT_Process(const tPS_ProtocolInput_t* pInput)
{
    uint16_t consumed;

    if ((pInput == NULL) || (pInput->pRxView == NULL) || (pInput->pService == NULL))
    {
        return;
    }

    if (PS_RxView_GetTotalLen(pInput->pRxView) == 0)
    {
        return;
    }

    if (PS_RBK_ReadByte(pInput->pRxView, 0) == PS_RBK_HEAD_BAT_0)
    {
        consumed = PS_RBK_ProcessMainFrame(pInput);
    }
    else
    {
        consumed = 1;
    }

    if ((pInput->pService->RxCommit != NULL) && (consumed > 0))
    {
        pInput->pService->RxCommit(pInput->pService->user_ctx, consumed);
    }
}

void PS_RBK_FAN_Process(const tPS_ProtocolInput_t* pInput)
{
    uint16_t consumed;

    if ((pInput == NULL) || (pInput->pRxView == NULL) || (pInput->pService == NULL))
    {
        return;
    }

    if (PS_RxView_GetTotalLen(pInput->pRxView) == 0)
    {
        return;
    }

    if (PS_RBK_ReadByte(pInput->pRxView, 0) == PS_RBK_HEAD_FAN_0)
    {
        consumed = PS_RBK_ProcessFanPass(pInput);
    }
    else
    {
        consumed = 1;
    }

    if ((pInput->pService->RxCommit != NULL) && (consumed > 0))
    {
        pInput->pService->RxCommit(pInput->pService->user_ctx, consumed);
    }
}

void PS_RBK_ReportTrigger(void)
{
    gsPSRBKReportPending = true;
    gsPSRBKReportRetryCnt = 0;
}

void PS_RBK_ReportTick50ms(void)
{
    if (!gsPSRBKReportPending)
    {
        return;
    }

    if (gsPSRBKReportRetryCnt >= 3)
    {
        gsPSRBKReportPending = false;
        gsPSRBKReportRetryCnt = 0;
        return;
    }

    gsPSRBKReportRetryCnt++;
    /* 预留: 后续在此处发送0x11主动告警报文. */
}

#endif
