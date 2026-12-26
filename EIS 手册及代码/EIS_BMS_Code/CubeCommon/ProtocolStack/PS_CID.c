/************************************** (C) Copyright 2022-2025 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            PS_CID.c
 * @brief           Depower IIC 从机协议栈 V1.00
 * @details         I2C 从机寄存器式协议: 写 1 字节寄存器地址选择点位, 读返回数据+CRC8;
 *                  写寄存器时使用 regaddr + payload + CRC8.
 * @attention       本文件的回调运行在 I2C 中断上下文, 仅允许快速查表、拷贝和 CRC 计算.
 * @author          zhuyongjun@depower.com.cn
 * @version         V1.00
 * @date            2026-05-14
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#include "PS_CID.h"

#ifdef PS_USED_PROTOCOL_CID

#include "MSP_CRC.h"
#include "MSP_SI2C.h"
#include "ProjectConfig.h"
#include <string.h>

#define DBG_LEVEL DBG_LOG
#define DBG_SECTION_NAME  "PS_CID"
#include <rtdbg.h>

#ifndef MSP_SI2C_BUF_SIZE
#define MSP_SI2C_BUF_SIZE 256u
#endif

#define PS_CID_READ_ADDR  ((uint8_t)(PS_CID_SLAVE_ADDR + 1u))
#define PS_CID_WRITE_ADDR ((uint8_t)(PS_CID_SLAVE_ADDR))
#define PS_CID_STATE_TIMEOUT_MS 5000u
#define PS_CID_DUMMY_BYTE 0xFFu

static uint32_t gsPSCIDLastCommTick = 0;
static uint8_t gsPSCIDTxBuf[MSP_SI2C_BUF_SIZE];

/**
 * @brief   在 CID 寄存器表中查找目标寄存器.
 */
static const tPS_CID_RegRegister_t* PS_CID_FindRegRegister(uint8_t num)
{
    uint8_t i;

    for (i = 0; ; i++)
    {
        if (gPS_CID_RegRegister[i].rw == PS_CID_COMM_NULL)
        {
            break;
        }

        if (gPS_CID_RegRegister[i].regnum == num)
        {
            return &gPS_CID_RegRegister[i];
        }
    }

    return NULL;
}

/**
 * @brief   在 CID Hook 表中查找目标寄存器 Hook.
 */
static const tPS_CID_RegHook_t* PS_CID_FindHookRegister(uint8_t num)
{
    uint8_t i;

    for (i = 0; ; i++)
    {
        if ((gPS_CID_RegHookRegister[i].pWbefore == NULL) &&
            (gPS_CID_RegHookRegister[i].pWafter == NULL) &&
            (gPS_CID_RegHookRegister[i].pRbefore == NULL) &&
            (gPS_CID_RegHookRegister[i].pRafter == NULL))
        {
            break;
        }

        if (gPS_CID_RegHookRegister[i].regnum == num)
        {
            return &gPS_CID_RegHookRegister[i];
        }
    }

    return NULL;
}

/**
 * @brief   计算 CID CRC8.
 */
static uint8_t PS_CID_CalcCrc8(uint8_t addr, const uint8_t* data, uint16_t len)
{
    uint16_t i;
    uint8_t crc = MSP_CRC_8_Calc(addr, 0);

    for (i = 0; i < len; i++)
    {
        crc = MSP_CRC_8_Calc(data[i], crc);
    }

    return crc;
}

/**
 * @brief   填充单字节无效响应.
 */
static void PS_CID_SetDummyTx(eMSP_SI2C_ENUM bus)
{
    uint8_t dummy = PS_CID_DUMMY_BYTE;
    MSP_SI2C_TX_SetData(bus, &dummy, 1);
}

/**
 * @brief   主机读取前填充 TX buffer.
 */
static void PS_CID_TxPrepare(eMSP_SI2C_ENUM bus, void* user_ctx)
{
    const tPS_CID_RegRegister_t* regpoint;
    const tPS_CID_RegHook_t* hook;
    uint8_t regaddr;

    (void)user_ctx;
    gsPSCIDLastCommTick = sys_gettick();

    regaddr = MSP_SI2C_TX_GetRegAddr(bus);
    regpoint = PS_CID_FindRegRegister(regaddr);
    if ((regpoint == NULL) || (regpoint->rw == PS_CID_COMM_WriteOnly))
    {
        PS_CID_SetDummyTx(bus);
        return;
    }

    if ((uint16_t)regpoint->reglen + 1u > MSP_SI2C_BUF_SIZE)
    {
        PS_CID_SetDummyTx(bus);
        return;
    }

    hook = PS_CID_FindHookRegister(regaddr);
    if ((hook != NULL) && (hook->pRbefore != NULL))
    {
        hook->pRbefore();
    }

    if (regpoint->regpointer != NULL)
    {
        memcpy(gsPSCIDTxBuf, regpoint->regpointer, regpoint->reglen);
        gsPSCIDTxBuf[regpoint->reglen] = PS_CID_CalcCrc8(PS_CID_READ_ADDR, gsPSCIDTxBuf, regpoint->reglen);
        MSP_SI2C_TX_SetData(bus, gsPSCIDTxBuf, (uint16_t)(regpoint->reglen + 1u));
    }
    else
    {
        PS_CID_SetDummyTx(bus);
    }

    if ((hook != NULL) && (hook->pRafter != NULL))
    {
        hook->pRafter();
    }
}

/**
 * @brief   主机写入 STOP 后处理 RX buffer.
 */
static void PS_CID_RxDone(eMSP_SI2C_ENUM bus, void* user_ctx)
{
    const tPS_CID_RegRegister_t* regpoint;
    const tPS_CID_RegHook_t* hook;
    uint8_t* buf;
    uint16_t len;
    uint8_t crc8;
    uint8_t regaddr;

    (void)user_ctx;
    gsPSCIDLastCommTick = sys_gettick();

    len = MSP_SI2C_RX_GetLen(bus);
    buf = MSP_SI2C_RX_GetData(bus);
    if ((buf == NULL) || (len == 0u))
    {
        return;
    }

    if (len == 1u)
    {
        return;
    }

    regaddr = buf[0];
    regpoint = PS_CID_FindRegRegister(regaddr);
    if (regpoint == NULL)
    {
        LOG_D("Reg %02x unknow.\n", regaddr);
        return;
    }

    if (regpoint->rw == PS_CID_COMM_ReadOnly)
    {
        LOG_D("Reg %02x is readonly.\n", regaddr);
        return;
    }

    if (len != (uint16_t)(regpoint->reglen + 2u))
    {
        LOG_D("Reg %02x write len err.\n", regaddr);
        return;
    }

    crc8 = PS_CID_CalcCrc8(PS_CID_WRITE_ADDR, buf, (uint16_t)(len - 1u));
    if (crc8 != buf[len - 1u])
    {
        LOG_D("Reg %02x crc err.\n", regaddr);
        return;
    }

    hook = PS_CID_FindHookRegister(regaddr);
    if ((hook != NULL) && (hook->pWbefore != NULL))
    {
        hook->pWbefore();
    }

    if (regpoint->regpointer != NULL)
    {
        memcpy(regpoint->regpointer, &buf[1], regpoint->reglen);
    }

    if ((hook != NULL) && (hook->pWafter != NULL))
    {
        hook->pWafter();
    }
}

void PS_CID_Init(void)
{
    gsPSCIDLastCommTick = 0;
    MSP_SI2C_SetSlaveAddr(PS_CID_USED_SI2C, PS_CID_SLAVE_ADDR);
    MSP_SI2C_RegisterHook(PS_CID_USED_SI2C, PS_CID_RxDone, PS_CID_TxPrepare, NULL);
    MSP_SI2C_Init(PS_CID_USED_SI2C);
}

void PS_CID_DeInit(void)
{
    MSP_SI2C_RegisterHook(PS_CID_USED_SI2C, NULL, NULL, NULL);
    MSP_SI2C_DeInit(PS_CID_USED_SI2C);
    gsPSCIDLastCommTick = 0;
}

bool PS_CID_StateGet(void)
{
    if (gsPSCIDLastCommTick == 0u)
    {
        return false;
    }

    return ((uint32_t)(sys_gettick() - gsPSCIDLastCommTick) < PS_CID_STATE_TIMEOUT_MS);
}

#endif
