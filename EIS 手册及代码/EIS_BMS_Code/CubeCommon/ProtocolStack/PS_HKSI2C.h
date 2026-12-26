/************************************** (C) Copyright 2022-2026 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            PS_HKSI2C.h
 * @brief           HK32L010 I2C slave display protocol.
 * @details         Provides table-driven register blocks for the MSP_SI2C interrupt driver.
 * @attention       Register storage may be updated from I2C interrupt context.
 * @author          zhuyongjun@depower.com.cn
 * @version         V1.00
 * @date            2026-05-22
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#ifndef __PS_HKSI2C_H__
#define __PS_HKSI2C_H__

#include "PS_DEF.h"
#include <stddef.h>
#include <stdint.h>

#ifdef PS_USED_PROTOCOL_HKSI2C

#ifndef MSP_USED_MODULE_SI2C
#error "PS_HKSI2C requires MSP_USED_MODULE_SI2C."
#endif

#define PS_HKSI2C_REG_KEY_BLOCK      (0x00u)
#define PS_HKSI2C_REG_STATUS_BLOCK   (0x10u)
#define PS_HKSI2C_REG_HISTORY_BLOCK  (0x40u)
#define PS_HKSI2C_REG_READ_BLOCK     (0xA0u)
#define PS_HKSI2C_HISTORY_COUNT      (5u)

/**
 * @brief   I2C slave protocol register access type.
 */
typedef enum
{
    ePS_HKSI2C_REG_READ_ONLY  = 0x01u,
    ePS_HKSI2C_REG_WRITE_ONLY = 0x02u,
    ePS_HKSI2C_REG_READ_WRITE = 0x03u,
    ePS_HKSI2C_REG_NULL       = 0xFFu,
} ePS_HKSI2C_RegRW_t;

/**
 * @brief   Port charge/discharge state used by the display protocol.
 */
typedef enum
{
    ePS_HKSI2C_PORT_IDLE      = 0x00u,
    ePS_HKSI2C_PORT_CHARGE    = 0x01u,
    ePS_HKSI2C_PORT_DISCHARGE = 0x02u,
} ePS_HKSI2C_PortState_t;

/**
 * @brief   Light mode used by the display protocol.
 */
typedef enum
{
    ePS_HKSI2C_LIGHT_OFF    = 0x00u,
    ePS_HKSI2C_LIGHT_ON     = 0x01u,
    ePS_HKSI2C_LIGHT_SOS    = 0x02u,
    ePS_HKSI2C_LIGHT_FLASH  = 0x03u,
} ePS_HKSI2C_LightMode_t;

#pragma pack(1)
/**
 * @brief   Six-byte binary date and time.
 * @note    Year is 2000 based, for example 26 means 2026.
 */
typedef struct
{
    uint8_t Year;
    uint8_t Month;
    uint8_t Day;
    uint8_t Hour;
    uint8_t Minute;
    uint8_t Second;
} tPS_HKSI2C_DateTime_t;

/**
 * @brief   Key event counters written by the I2C master.
 * @note    Application compares the new counter with the previous value to detect every trigger.
 */
typedef struct
{
    uint8_t ShortPressCount;
    uint8_t LongPressCount;
    uint8_t DoubleClickCount;
} tPS_HKSI2C_KeyBlock_t;

/**
 * @brief   Display status block written by the I2C master.
 */
typedef struct
{
    uint8_t SocPercent;
    uint16_t C1InputPower10W;
    uint16_t C2InputPower10W;
    uint16_t C1OutputPower10W;
    uint16_t C2OutputPower10W;
    uint16_t A1OutputPower10W;
    uint32_t UseDurationMin;
    uint16_t CycleCount;
    uint16_t Cell1VoltageMv;
    uint16_t Cell2VoltageMv;
    tPS_HKSI2C_DateTime_t DateTime;
    int16_t Temperature10C;
    uint8_t C1PortState;
    uint8_t C2PortState;
    uint8_t A1PortState;
    uint8_t LowCurrentMode;
    uint8_t HealthPercent;
    uint8_t LightMode;
} tPS_HKSI2C_StatusBlock_t;

/**
 * @brief   Voltage exception history record.
 */
typedef struct
{
    uint16_t VoltageMv;
    tPS_HKSI2C_DateTime_t Time;
} tPS_HKSI2C_VoltageHistory_t;

/**
 * @brief   Temperature exception history record.
 */
typedef struct
{
    int16_t Temperature10C;
    tPS_HKSI2C_DateTime_t Time;
} tPS_HKSI2C_TempHistory_t;

/**
 * @brief   Exception history block written by the I2C master.
 */
typedef struct
{
    tPS_HKSI2C_VoltageHistory_t Voltage[PS_HKSI2C_HISTORY_COUNT];
    tPS_HKSI2C_TempHistory_t Temperature[PS_HKSI2C_HISTORY_COUNT];
} tPS_HKSI2C_HistoryBlock_t;

/**
 * @brief   Read-only block returned to the I2C master.
 */
typedef struct
{
    int16_t TempSample1_10C;
    int16_t TempSample2_10C;
    uint32_t BmsProtectStatus;
} tPS_HKSI2C_ReadBlock_t;

/**
 * @brief   Protocol runtime counters for debug and diagnostics.
 */
typedef struct
{
    uint16_t RxFrameCount;
    uint16_t TxFrameCount;
    uint16_t CrcErrCount;
    uint16_t LenErrCount;
    uint16_t AddrErrCount;
    uint16_t AccessErrCount;
} tPS_HKSI2C_Runtime_t;

/**
 * @brief   Register mapping item.
 */
typedef struct
{
    uint8_t RegNum;
    ePS_HKSI2C_RegRW_t Rw;
    volatile uint8_t* RegPointer;
    uint8_t RegLen;
    void (*pWBefore)(void);
    void (*pWAfter)(void);
    void (*pRBefore)(void);
    void (*pRAfter)(void);
} tPS_HKSI2C_RegRegister_t;
#pragma pack()

extern volatile tPS_HKSI2C_KeyBlock_t gPS_HKSI2C_KeyBlock;
extern volatile tPS_HKSI2C_StatusBlock_t gPS_HKSI2C_StatusBlock;
extern volatile tPS_HKSI2C_HistoryBlock_t gPS_HKSI2C_HistoryBlock;
extern volatile tPS_HKSI2C_ReadBlock_t gPS_HKSI2C_ReadBlock;
extern volatile tPS_HKSI2C_Runtime_t gPS_HKSI2C_Runtime;
extern const tPS_HKSI2C_RegRegister_t gPS_HKSI2C_RegRegister[];

extern void PS_HKSI2C_Init(void);
extern void PS_HKSI2C_DeInit(void);
extern void PS_HKSI2C_Process(void);
extern void PS_HKSI2C_SetReadBlock(const tPS_HKSI2C_ReadBlock_t* pBlock);

#endif

#endif
