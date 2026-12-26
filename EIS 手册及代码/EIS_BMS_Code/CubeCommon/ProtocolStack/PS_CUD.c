/************************************** (C) Copyright 2022-2025 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            PS_CUD.c
 * @brief           Depower UART 协议栈 V1.00
 * @details         纯协议引擎: 基于零拷贝视图解析, 通过回调完成应答、核销与链路复位.
 * @author          zhuyongjun@depower.com.cn
 * @version         V1.00
 * @date            2026-05-13
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#include "PS_CUD.h"

#ifdef PS_USED_PROTOCOL_CUD

#include "ProjectConfig.h"
#include "SSP_EIS.h"
#include "MSP_CRC.h"

#include <string.h>

#define DBG_LEVEL DBG_LOG
#define DBG_SECTION_NAME  "PS_CUD"
#include <rtdbg.h>

#define PS_CUD_PACK_LEN_TOO_LARGE  0xFFFEu
#define PS_CUD_PACK_LEN_ERR_OPCODE 0xFFFFu

/**
 * @brief   在协议寄存器表中查找目标寄存器.
 */
static const tPS_CUD_RegRegister_t* PS_CUD_FindRegRegister(const tPS_CUD_RegRegister_t* reglist, uint8_t num)
{
    uint8_t i;

    for (i = 0; ; i++)
    {
        if (reglist[i].rw == PS_CUD_COMM_NULL)
        {
            break;
        }

        if (reglist[i].regnum == num)
        {
            return &reglist[i];
        }
    }

    return NULL;
}

/**
 * @brief   在协议 Hook 表中查找目标寄存器 Hook.
 */
static const tPS_CUD_RegHook_t* PS_CUD_FindHookRegister(const tPS_CUD_RegHook_t* hooklist, uint8_t num)
{
    uint8_t i;

    for (i = 0; ; i++)
    {
        if ((hooklist[i].pWbefore == NULL) &&
            (hooklist[i].pWafter == NULL) &&
            (hooklist[i].pRbefore == NULL) &&
            (hooklist[i].pRafter == NULL))
        {
            break;
        }

        if (hooklist[i].regnum == num)
        {
            return &hooklist[i];
        }
    }

    return NULL;
}

/**
 * @brief   发送错误应答.
 */
static void PS_CUD_SendError(const tPS_Service_t* pService, ePS_CUD_CommErrCode_t err_code)
{
    if (SSP_EIS_IsShutdownPending())
    {
        return;
    }
    uint8_t err_pack[5];
    uint16_t crc;

    if ((pService == NULL) || (pService->SendPack == NULL))
    {
        return;
    }

    err_pack[0] = PS_CUD_PROTOCOL_ADDR;
    err_pack[1] = PS_CUD_COMM_Error;
    err_pack[2] = (uint8_t)err_code;

    crc = MSP_CRC_16_XMODEM(0, err_pack, 3);
    err_pack[3] = (uint8_t)(crc >> 8);
    err_pack[4] = (uint8_t)crc;

    if (pService->SendPack(pService->user_ctx, err_pack, sizeof(err_pack)) != sizeof(err_pack))
    {
        LOG_E("CUD error response queue full.\n");
    }
}

/**
 * @brief   按无中间拷贝方式发送分段应答.
 */
static void PS_CUD_SendMultiPart(const tPS_Service_t* pService, uint8_t opcode, uint8_t regaddr, uint8_t oplen, const uint8_t* data)
{
    uint8_t tx_pack[MSP_UART_BUFSIZE];
    uint16_t tx_len;
    uint16_t crc;

    if ((pService == NULL) || (pService->SendPack == NULL))
    {
        return;
    }

    tx_len = (uint16_t)(6u + oplen);
    if (tx_len > sizeof(tx_pack))
    {
        LOG_E("CUD response too large.\n");
        return;
    }

    tx_pack[0] = PS_CUD_PROTOCOL_ADDR;
    tx_pack[1] = opcode;
    tx_pack[2] = regaddr;
    tx_pack[3] = oplen;

    crc = MSP_CRC_16_XMODEM(0, tx_pack, 4);
    if (oplen > 0u)
    {
        if (data != NULL)
        {
            memcpy(&tx_pack[4], data, oplen);
        }
        else
        {
            memset(&tx_pack[4], 0, oplen);
        }
        crc = MSP_CRC_16_XMODEM(crc, &tx_pack[4], oplen);
    }

    tx_pack[tx_len - 2u] = (uint8_t)(crc >> 8);
    tx_pack[tx_len - 1u] = (uint8_t)crc;
    if (pService->SendPack(pService->user_ctx, tx_pack, tx_len) != tx_len)
    {
        LOG_E("CUD response queue full.\n");
    }
}

/**
 * @brief   计算当前协议帧理论长度.
 */
static uint16_t PS_CUD_GetExpectedPackLen(const tPS_RxView_t* pRxView)
{
    uint8_t cmd;
    uint8_t oplen;
    uint8_t wlen;
    uint16_t total;

    total = PS_RxView_GetTotalLen(pRxView);
    if (total < 2)
    {
        return 0;
    }

    cmd = PS_RxView_ReadByte(pRxView, 1);

    if (cmd == PS_CUD_COMM_ReadOnly)
    {
        return (total < 6) ? 0 : 6;
    }

    if (cmd == PS_CUD_COMM_WriteOnly)
    {
        if (total < 4)
        {
            return 0;
        }

        oplen = PS_RxView_ReadByte(pRxView, 3);
        if (oplen > (MSP_UART_BUFSIZE - 10))
        {
            return PS_CUD_PACK_LEN_TOO_LARGE;
        }

        return (uint16_t)(6 + oplen);
    }

    if (cmd == PS_CUD_COMM_ReadWrite)
    {
        if (total < 6)
        {
            return 0;
        }

        wlen = PS_RxView_ReadByte(pRxView, 5);
        if (wlen > (MSP_UART_BUFSIZE - 10))
        {
            return PS_CUD_PACK_LEN_TOO_LARGE;
        }

        return (uint16_t)(8 + wlen);
    }

    return PS_CUD_PACK_LEN_ERR_OPCODE;
}

/**
 * @brief   对当前协议帧进行 CRC 校验.
 */
static bool PS_CUD_CheckCrc(const tPS_RxView_t* pRxView, uint16_t len)
{
    uint16_t rx_crc;
    uint16_t calc_crc;
    uint16_t i;

    rx_crc = (uint16_t)(((uint16_t)PS_RxView_ReadByte(pRxView, (uint16_t)(len - 2)) << 8) |
             PS_RxView_ReadByte(pRxView, (uint16_t)(len - 1)));

    calc_crc = 0;
    for (i = 0; i < (uint16_t)(len - 2); i++)
    {
        uint8_t data = PS_RxView_ReadByte(pRxView, i);
        calc_crc = MSP_CRC_16_XMODEM(calc_crc, &data, 1);
    }

    return (rx_crc == calc_crc);
}

/**
 * @brief   执行单帧协议读写处理.
 * @return  true 表示已处理并完成核销, false 表示未完成核销.
 */
static bool PS_CUD_ProcessOneFrame(const tPS_ProtocolInput_t* pInput)
{
    const tPS_CUD_RegRegister_t* regpoint;
    const tPS_CUD_RegRegister_t* writepoint;
    const tPS_CUD_RegHook_t* hook;
    const tPS_CUD_RegHook_t* whook;
    const tPS_CUD_RegHook_t* rhook;
    const tPS_Service_t* pService;
    const tPS_RxView_t* pRxView;
    uint16_t pack_len;
    uint8_t opcode;
    uint8_t regaddr;
    uint8_t oplen;
    uint8_t waddr;
    uint8_t wlen;
    uint8_t j;

    pService = pInput->pService;
    pRxView = pInput->pRxView;

    pack_len = PS_CUD_GetExpectedPackLen(pRxView);
    if (pack_len == 0)
    {
        /* Keep the header until the rest of this fragmented frame arrives. */
        return false;
    }

    if (pack_len == PS_CUD_PACK_LEN_TOO_LARGE)
    {
        if ((pService != NULL) && (pService->RxCommit != NULL))
        {
            pService->RxCommit(pService->user_ctx, 1);
        }
        return false;
    }

    if (pack_len == PS_CUD_PACK_LEN_ERR_OPCODE)
    {
        PS_CUD_SendError(pService, PS_CUD_COMM_ERR_ILLEGAL_FUNC);
        if ((pService != NULL) && (pService->RxCommit != NULL))
        {
            pService->RxCommit(pService->user_ctx, 1);
        }
        return false;
    }

    if (PS_RxView_GetTotalLen(pRxView) < pack_len)
    {
        /* The router applies a bounded timeout to an incomplete frame. */
        return false;
    }

    if (!PS_CUD_CheckCrc(pRxView, pack_len))
    {
        LOG_D("CRC ERR.\n");
        PS_CUD_SendError(pService, PS_CUD_COMM_ERR_CRC);
        if ((pService != NULL) && (pService->RxCommit != NULL))
        {
            pService->RxCommit(pService->user_ctx, 1);
        }
        return false;
    }

    opcode = PS_RxView_ReadByte(pRxView, 1);
    regaddr = PS_RxView_ReadByte(pRxView, 2);
    oplen = PS_RxView_ReadByte(pRxView, 3);

    if (!SSP_EIS_ShutdownAllowsRequest(opcode, regaddr, oplen,
                                       PS_RxView_ReadByte(pRxView, 4u)))
    {
        if ((pService != NULL) && (pService->RxCommit != NULL))
        {
            pService->RxCommit(pService->user_ctx, pack_len);
        }
        return true; /* Silently discard; no register writes or hooks. */
    }

    regpoint = PS_CUD_FindRegRegister(gPS_CUD_RegRegister, regaddr);
    if (regpoint == NULL)
    {
        LOG_D("Reg %02x unknow.\n", regaddr);
        PS_CUD_SendError(pService, PS_CUD_COMM_ERR_ILLEGAL_DATA_ADDR);
        if ((pService != NULL) && (pService->RxCommit != NULL))
        {
            pService->RxCommit(pService->user_ctx, pack_len);
        }
        return true;
    }

    /* Replay requests are atomic: a short write must not reuse old points. */
    if ((oplen > regpoint->reglen) || (oplen > (MSP_UART_BUFSIZE - 10)) ||
        ((opcode == PS_CUD_COMM_WriteOnly) && (regaddr == 0xBEu) &&
         (oplen != regpoint->reglen)))
    {
        LOG_D("Reg %02x oplen out of range.\n", regaddr);
        PS_CUD_SendError(pService, PS_CUD_COMM_ERR_DATA_LEN);
        if ((pService != NULL) && (pService->RxCommit != NULL))
        {
            pService->RxCommit(pService->user_ctx, pack_len);
        }
        return true;
    }

    hook = PS_CUD_FindHookRegister(gPS_CUD_RegHookRegister, regaddr);

    switch (opcode)
    {
        case PS_CUD_COMM_ReadOnly:
        {
            if (regpoint->rw == PS_CUD_COMM_WriteOnly)
            {
                PS_CUD_SendError(pService, PS_CUD_COMM_ERR_ILLEGAL_FUNC);
                if ((pService != NULL) && (pService->RxCommit != NULL))
                {
                    pService->RxCommit(pService->user_ctx, pack_len);
                }
                return true;
            }

            if ((hook != NULL) && (hook->pRbefore != NULL))
            {
                hook->pRbefore();
            }

            if (regpoint->regpointer != NULL)
            {
                PS_CUD_SendMultiPart(pService, PS_CUD_COMM_ReadOnly, regaddr, oplen, regpoint->regpointer);
            }

            if ((hook != NULL) && (hook->pRafter != NULL))
            {
                hook->pRafter();
            }

            if ((pService != NULL) && (pService->RxCommit != NULL))
            {
                pService->RxCommit(pService->user_ctx, pack_len);
            }
            return true;
        }

        case PS_CUD_COMM_WriteOnly:
        {
            if (regpoint->rw == PS_CUD_COMM_ReadOnly)
            {
                PS_CUD_SendError(pService, PS_CUD_COMM_ERR_ILLEGAL_FUNC);
                if ((pService != NULL) && (pService->RxCommit != NULL))
                {
                    pService->RxCommit(pService->user_ctx, pack_len);
                }
                return true;
            }

            if ((hook != NULL) && (hook->pWbefore != NULL))
            {
                hook->pWbefore();
            }

            if (regpoint->regpointer != NULL)
            {
                for (j = 0; j < oplen; j++)
                {
                    regpoint->regpointer[j] = PS_RxView_ReadByte(pRxView, (uint16_t)(4 + j));
                }
            }

            PS_CUD_SendMultiPart(pService, PS_CUD_COMM_WriteOnly, regaddr, oplen, NULL);

            if ((hook != NULL) && (hook->pWafter != NULL))
            {
                hook->pWafter();
            }

            if ((pService != NULL) && (pService->RxCommit != NULL))
            {
                pService->RxCommit(pService->user_ctx, pack_len);
            }
            return true;
        }

        case PS_CUD_COMM_ReadWrite:
        {
            if (regpoint->rw == PS_CUD_COMM_WriteOnly)
            {
                PS_CUD_SendError(pService, PS_CUD_COMM_ERR_ILLEGAL_FUNC);
                if ((pService != NULL) && (pService->RxCommit != NULL))
                {
                    pService->RxCommit(pService->user_ctx, pack_len);
                }
                return true;
            }

            waddr = PS_RxView_ReadByte(pRxView, 4);
            wlen = PS_RxView_ReadByte(pRxView, 5);

            writepoint = PS_CUD_FindRegRegister(gPS_CUD_RegRegister, waddr);
            if (writepoint == NULL)
            {
                PS_CUD_SendError(pService, PS_CUD_COMM_ERR_ILLEGAL_DATA_ADDR);
                if ((pService != NULL) && (pService->RxCommit != NULL))
                {
                    pService->RxCommit(pService->user_ctx, pack_len);
                }
                return true;
            }

            if ((wlen > writepoint->reglen) || (wlen > (MSP_UART_BUFSIZE - 10)) ||
                ((waddr == 0xBEu) && (wlen != writepoint->reglen)))
            {
                PS_CUD_SendError(pService, PS_CUD_COMM_ERR_DATA_LEN);
                if ((pService != NULL) && (pService->RxCommit != NULL))
                {
                    pService->RxCommit(pService->user_ctx, pack_len);
                }
                return true;
            }

            if (writepoint->rw == PS_CUD_COMM_ReadOnly)
            {
                PS_CUD_SendError(pService, PS_CUD_COMM_ERR_ILLEGAL_FUNC);
                if ((pService != NULL) && (pService->RxCommit != NULL))
                {
                    pService->RxCommit(pService->user_ctx, pack_len);
                }
                return true;
            }

            whook = PS_CUD_FindHookRegister(gPS_CUD_RegHookRegister, waddr);
            if ((whook != NULL) && (whook->pWbefore != NULL))
            {
                whook->pWbefore();
            }

            if (writepoint->regpointer != NULL)
            {
                for (j = 0; j < wlen; j++)
                {
                    writepoint->regpointer[j] = PS_RxView_ReadByte(pRxView, (uint16_t)(6 + j));
                }
            }

            if ((whook != NULL) && (whook->pWafter != NULL))
            {
                whook->pWafter();
            }

            rhook = PS_CUD_FindHookRegister(gPS_CUD_RegHookRegister, regaddr);
            if ((rhook != NULL) && (rhook->pRbefore != NULL))
            {
                rhook->pRbefore();
            }

            if (regpoint->regpointer != NULL)
            {
                PS_CUD_SendMultiPart(pService, PS_CUD_COMM_ReadWrite, regaddr, oplen, regpoint->regpointer);
            }
            else
            {
                PS_CUD_SendMultiPart(pService, PS_CUD_COMM_ReadWrite, regaddr, oplen, NULL);
            }

            if ((rhook != NULL) && (rhook->pRafter != NULL))
            {
                rhook->pRafter();
            }

            if ((pService != NULL) && (pService->RxCommit != NULL))
            {
                pService->RxCommit(pService->user_ctx, pack_len);
            }
            return true;
        }

        default:
        {
            PS_CUD_SendError(pService, PS_CUD_COMM_ERR_ILLEGAL_FUNC);
            if ((pService != NULL) && (pService->RxCommit != NULL))
            {
                pService->RxCommit(pService->user_ctx, 1);
            }
            return false;
        }
    }
}

/**
 * @brief   协议栈初始化.
 */
void PS_CUD_Init(void)
{
}

/**
 * @brief   协议栈反初始化.
 */
void PS_CUD_DeInit(void)
{
}

/**
 * @brief   CUD 协议处理入口.
 */
void PS_CUD_Process(const tPS_ProtocolInput_t* pInput)
{
    if ((pInput == NULL) || (pInput->pRxView == NULL) || (pInput->pService == NULL))
    {
        return;
    }

    (void)PS_CUD_ProcessOneFrame(pInput);
}

#endif
