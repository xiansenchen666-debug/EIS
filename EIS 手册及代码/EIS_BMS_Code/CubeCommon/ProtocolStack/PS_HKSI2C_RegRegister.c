/************************************** (C) Copyright 2022-2026 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            PS_HKSI2C_RegRegister.c
 * @brief           HK32L010 I2C slave protocol register map.
 * @details         Keeps protocol register blocks table-driven for application-side maintenance.
 * @author          zhuyongjun@depower.com.cn
 * @version         V1.00
 * @date            2026-05-22
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#include "PS_HKSI2C.h"

#ifdef PS_USED_PROTOCOL_HKSI2C

const tPS_HKSI2C_RegRegister_t gPS_HKSI2C_RegRegister[] =
{
    {
        PS_HKSI2C_REG_KEY_BLOCK,
        ePS_HKSI2C_REG_WRITE_ONLY,
        (volatile uint8_t*)&gPS_HKSI2C_KeyBlock,
        sizeof(gPS_HKSI2C_KeyBlock),
        NULL,
        NULL,
        NULL,
        NULL
    },
    {
        PS_HKSI2C_REG_STATUS_BLOCK,
        ePS_HKSI2C_REG_WRITE_ONLY,
        (volatile uint8_t*)&gPS_HKSI2C_StatusBlock,
        sizeof(gPS_HKSI2C_StatusBlock),
        NULL,
        NULL,
        NULL,
        NULL
    },
    {
        PS_HKSI2C_REG_HISTORY_BLOCK,
        ePS_HKSI2C_REG_WRITE_ONLY,
        (volatile uint8_t*)&gPS_HKSI2C_HistoryBlock,
        sizeof(gPS_HKSI2C_HistoryBlock),
        NULL,
        NULL,
        NULL,
        NULL
    },
    {
        PS_HKSI2C_REG_READ_BLOCK,
        ePS_HKSI2C_REG_READ_ONLY,
        (volatile uint8_t*)&gPS_HKSI2C_ReadBlock,
        sizeof(gPS_HKSI2C_ReadBlock),
        NULL,
        NULL,
        NULL,
        NULL
    },
    {
        0xFFu,
        ePS_HKSI2C_REG_NULL,
        NULL,
        0u,
        NULL,
        NULL,
        NULL,
        NULL
    },
};

#endif
