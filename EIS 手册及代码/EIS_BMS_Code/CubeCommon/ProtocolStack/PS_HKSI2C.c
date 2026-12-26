/************************************** (C) Copyright 2022-2026 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            PS_HKSI2C.c
 * @brief           HK32L010 I2C slave display protocol.
 * @details         Parses register-block frames from MSP_SI2C and returns read-only data with CRC8.
 * @attention       RX and TX callbacks run from I2C interrupt context; keep hooks short and non-blocking.
 * @author          zhuyongjun@depower.com.cn
 * @version         V1.00
 * @date            2026-05-22
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#include "ProjectConfig.h"
#include "MSP_SI2C.h"
#include "PS_HKSI2C.h"

#ifdef PS_USED_PROTOCOL_HKSI2C

#ifndef PS_HKSI2C_USED_SI2C
#define PS_HKSI2C_USED_SI2C eMSP_SI2C_COMM
#endif

#ifndef PS_HKSI2C_ADDR_8BIT
#define PS_HKSI2C_ADDR_8BIT (0x90u)
#endif

#define PS_HKSI2C_CRC_POLY        (0x07u)
#define PS_HKSI2C_READ_FRAME_SIZE ((uint8_t)(sizeof(tPS_HKSI2C_ReadBlock_t) + 1u))

volatile tPS_HKSI2C_KeyBlock_t gPS_HKSI2C_KeyBlock;
volatile tPS_HKSI2C_StatusBlock_t gPS_HKSI2C_StatusBlock;
volatile tPS_HKSI2C_HistoryBlock_t gPS_HKSI2C_HistoryBlock;
volatile tPS_HKSI2C_ReadBlock_t gPS_HKSI2C_ReadBlock;
volatile tPS_HKSI2C_Runtime_t gPS_HKSI2C_Runtime;

static volatile uint8_t gsPS_HKSI2C_ReadReg = PS_HKSI2C_REG_READ_BLOCK;
static uint8_t gsPS_HKSI2C_TxFrame[PS_HKSI2C_READ_FRAME_SIZE];

/**
 * @brief   Update CRC8/ATM byte.
 * @param   crc Current CRC value.
 * @param   data Input byte.
 * @return  Updated CRC value.
 */
static uint8_t PS_HKSI2C_Crc8Update(uint8_t crc, uint8_t data)
{
    uint8_t bit;

    crc ^= data;
    for (bit = 0u; bit < 8u; bit++)
    {
        if ((crc & 0x80u) != 0u)
        {
            crc = (uint8_t)((crc << 1u) ^ PS_HKSI2C_CRC_POLY);
        }
        else
        {
            crc <<= 1u;
        }
    }

    return crc;
}

/**
 * @brief   Calculate CRC8/ATM.
 * @param   pData Input data.
 * @param   len Input length.
 * @return  CRC8 value.
 */
static uint8_t PS_HKSI2C_Crc8Calc(const uint8_t* pData, uint16_t len)
{
    uint16_t i;
    uint8_t crc = 0u;

    for (i = 0u; i < len; i++)
    {
        crc = PS_HKSI2C_Crc8Update(crc, pData[i]);
    }

    return crc;
}

/**
 * @brief   Find a protocol register map item.
 * @param   reg Register address.
 * @return  Register map item, or NULL when not found.
 */
static const tPS_HKSI2C_RegRegister_t* PS_HKSI2C_FindReg(uint8_t reg)
{
    const tPS_HKSI2C_RegRegister_t* pReg = gPS_HKSI2C_RegRegister;

    while (pReg->Rw != ePS_HKSI2C_REG_NULL)
    {
        if (pReg->RegNum == reg)
        {
            return pReg;
        }

        pReg++;
    }

    return NULL;
}

/**
 * @brief   Check whether a register allows write access.
 * @param   pReg Register map item.
 * @return  Nonzero if writable.
 */
static uint8_t PS_HKSI2C_IsWritable(const tPS_HKSI2C_RegRegister_t* pReg)
{
    return (uint8_t)((pReg->Rw == ePS_HKSI2C_REG_WRITE_ONLY) ||
                     (pReg->Rw == ePS_HKSI2C_REG_READ_WRITE));
}

/**
 * @brief   Check whether a register allows read access.
 * @param   pReg Register map item.
 * @return  Nonzero if readable.
 */
static uint8_t PS_HKSI2C_IsReadable(const tPS_HKSI2C_RegRegister_t* pReg)
{
    return (uint8_t)((pReg->Rw == ePS_HKSI2C_REG_READ_ONLY) ||
                     (pReg->Rw == ePS_HKSI2C_REG_READ_WRITE));
}

/**
 * @brief   Copy bytes from protocol RX data into volatile register storage.
 * @param   pDst Destination register storage.
 * @param   pSrc Source data.
 * @param   len Length in bytes.
 */
static void PS_HKSI2C_CopyIn(volatile uint8_t* pDst, const uint8_t* pSrc, uint8_t len)
{
    uint8_t i;

    for (i = 0u; i < len; i++)
    {
        pDst[i] = pSrc[i];
    }
}

/**
 * @brief   Copy bytes from volatile register storage into TX data.
 * @param   pDst Destination TX data.
 * @param   pSrc Source register storage.
 * @param   len Length in bytes.
 */
static void PS_HKSI2C_CopyOut(uint8_t* pDst, volatile uint8_t* pSrc, uint8_t len)
{
    uint8_t i;

    for (i = 0u; i < len; i++)
    {
        pDst[i] = pSrc[i];
    }
}

/**
 * @brief   Handle a validated write frame.
 * @param   pReg Register map item.
 * @param   pData Payload data.
 * @param   dataLen Payload length.
 */
static void PS_HKSI2C_HandleWrite(const tPS_HKSI2C_RegRegister_t* pReg,
                                  const uint8_t* pData,
                                  uint16_t dataLen)
{
    if (PS_HKSI2C_IsWritable(pReg) == 0u)
    {
        gPS_HKSI2C_Runtime.AccessErrCount++;
        return;
    }

    if (dataLen != pReg->RegLen)
    {
        gPS_HKSI2C_Runtime.LenErrCount++;
        return;
    }

    if (pReg->pWBefore != NULL)
    {
        pReg->pWBefore();
    }

    PS_HKSI2C_CopyIn(pReg->RegPointer, pData, pReg->RegLen);

    if (pReg->pWAfter != NULL)
    {
        pReg->pWAfter();
    }

    gPS_HKSI2C_Runtime.RxFrameCount++;
}

/**
 * @brief   MSP_SI2C RX done callback.
 * @param   bus SI2C bus enum.
 * @param   user_ctx User context.
 */
static void PS_HKSI2C_RxDone(eMSP_SI2C_ENUM bus, void* user_ctx)
{
    uint8_t* pFrame;
    uint16_t len;
    uint16_t dataLen;
    uint8_t reg;
    const tPS_HKSI2C_RegRegister_t* pReg;

    (void)user_ctx;

    len = MSP_SI2C_RX_GetLen(bus);
    pFrame = MSP_SI2C_RX_GetData(bus);
    if ((pFrame == NULL) || (len < 2u))
    {
        gPS_HKSI2C_Runtime.LenErrCount++;
        return;
    }

    if (PS_HKSI2C_Crc8Calc(pFrame, (uint16_t)(len - 1u)) != pFrame[len - 1u])
    {
        gPS_HKSI2C_Runtime.CrcErrCount++;
        return;
    }

    reg = pFrame[0];
    pReg = PS_HKSI2C_FindReg(reg);
    if (pReg == NULL)
    {
        gPS_HKSI2C_Runtime.AddrErrCount++;
        return;
    }

    dataLen = (uint16_t)(len - 2u);
    if (dataLen == 0u)
    {
        if (PS_HKSI2C_IsReadable(pReg) != 0u)
        {
            gsPS_HKSI2C_ReadReg = reg;
        }
        else
        {
            gPS_HKSI2C_Runtime.AccessErrCount++;
        }
        return;
    }

    PS_HKSI2C_HandleWrite(pReg, &pFrame[1], dataLen);
}

/**
 * @brief   Prepare an error response for invalid read transactions.
 * @param   bus SI2C bus enum.
 * @param   reg Requested register.
 */
static void PS_HKSI2C_SetInvalidTx(eMSP_SI2C_ENUM bus, uint8_t reg)
{
    uint8_t crc;

    gsPS_HKSI2C_TxFrame[0] = 0xFFu;
    crc = PS_HKSI2C_Crc8Update(0u, reg);
    gsPS_HKSI2C_TxFrame[1] = PS_HKSI2C_Crc8Update(crc, gsPS_HKSI2C_TxFrame[0]);
    MSP_SI2C_TX_SetData(bus, gsPS_HKSI2C_TxFrame, 2u);
}

/**
 * @brief   MSP_SI2C TX prepare callback.
 * @param   bus SI2C bus enum.
 * @param   user_ctx User context.
 */
static void PS_HKSI2C_TxPrepare(eMSP_SI2C_ENUM bus, void* user_ctx)
{
    uint8_t crc;
    uint8_t i;
    uint8_t reg;
    const tPS_HKSI2C_RegRegister_t* pReg;

    (void)user_ctx;

    reg = gsPS_HKSI2C_ReadReg;
    pReg = PS_HKSI2C_FindReg(reg);
    if ((pReg == NULL) || (PS_HKSI2C_IsReadable(pReg) == 0u))
    {
        PS_HKSI2C_SetInvalidTx(bus, reg);
        return;
    }

    if ((uint16_t)pReg->RegLen > (uint16_t)(sizeof(gsPS_HKSI2C_TxFrame) - 1u))
    {
        PS_HKSI2C_SetInvalidTx(bus, reg);
        gPS_HKSI2C_Runtime.LenErrCount++;
        return;
    }

    if (pReg->pRBefore != NULL)
    {
        pReg->pRBefore();
    }

    PS_HKSI2C_CopyOut(gsPS_HKSI2C_TxFrame, pReg->RegPointer, pReg->RegLen);
    crc = PS_HKSI2C_Crc8Update(0u, reg);
    for (i = 0u; i < pReg->RegLen; i++)
    {
        crc = PS_HKSI2C_Crc8Update(crc, gsPS_HKSI2C_TxFrame[i]);
    }
    gsPS_HKSI2C_TxFrame[pReg->RegLen] = crc;
    MSP_SI2C_TX_SetData(bus, gsPS_HKSI2C_TxFrame, (uint16_t)(pReg->RegLen + 1u));

    if (pReg->pRAfter != NULL)
    {
        pReg->pRAfter();
    }

    gPS_HKSI2C_Runtime.TxFrameCount++;
}

/**
 * @brief   Initialize protocol and bind it to MSP_SI2C.
 */
void PS_HKSI2C_Init(void)
{
    MSP_SI2C_SetSlaveAddr(PS_HKSI2C_USED_SI2C, (uint8_t)(PS_HKSI2C_ADDR_8BIT >> 1u));
    MSP_SI2C_RegisterHook(PS_HKSI2C_USED_SI2C,
                          PS_HKSI2C_RxDone,
                          PS_HKSI2C_TxPrepare,
                          NULL);
    MSP_SI2C_Init(PS_HKSI2C_USED_SI2C);
}

/**
 * @brief   Deinitialize protocol and slave I2C.
 */
void PS_HKSI2C_DeInit(void)
{
    MSP_SI2C_DeInit(PS_HKSI2C_USED_SI2C);
    MSP_SI2C_RegisterHook(PS_HKSI2C_USED_SI2C, NULL, NULL, NULL);
}

/**
 * @brief   Protocol periodic process.
 * @note    Reserved for future main-context work. Current protocol work is interrupt-driven.
 */
void PS_HKSI2C_Process(void)
{
}

/**
 * @brief   Update read-only protocol block from application data.
 * @param   pBlock New read-only block value.
 */
void PS_HKSI2C_SetReadBlock(const tPS_HKSI2C_ReadBlock_t* pBlock)
{
    if (pBlock == NULL)
    {
        return;
    }

    PS_HKSI2C_CopyIn((volatile uint8_t*)&gPS_HKSI2C_ReadBlock,
                     (const uint8_t*)pBlock,
                     sizeof(gPS_HKSI2C_ReadBlock));
}

#endif
