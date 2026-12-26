/************************************** (C) Copyright 2022-2025 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            PS_CID_RegRegister.c
 * @brief           Depower IIC 协议寄存器映射表
 * @details         与 CUD 保持相同寄存器点位, 仅负责 CID 点位与 DataCenter/项目变量的 projection 映射.
 * @author          zhuyongjun@depower.com.cn
 * @version         V1.00
 * @date            2026-05-14
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#include "PS_CID.h"

#ifdef PS_USED_PROTOCOL_CID

#include "main.h"
#include "data_center.h"

static const uint8_t csBootAppRunState = 1;

const tPS_CID_RegRegister_t gPS_CID_RegRegister[] =
{
    {0x60, PS_CID_COMM_ReadOnly, (uint8_t*)&gDataCenter.Time,      sizeof(gDataCenter.Time)},
    {0x70, PS_CID_COMM_ReadOnly, (uint8_t*)&gDataCenter.Version,   sizeof(gDataCenter.Version)},
    {0x80, PS_CID_COMM_ReadOnly, (uint8_t*)&gDataCenter.Sample,    sizeof(gDataCenter.Sample)},
    {0x90, PS_CID_COMM_ReadOnly, (uint8_t*)&gDataCenter.FeatTotal, sizeof(gDataCenter.FeatTotal)},
    {0x91, PS_CID_COMM_ReadOnly, (uint8_t*)&gDataCenter.FeatVolt,  sizeof(gDataCenter.FeatVolt)},
    {0x92, PS_CID_COMM_ReadOnly, (uint8_t*)&gDataCenter.FeatCurr,  sizeof(gDataCenter.FeatCurr)},
    {0x93, PS_CID_COMM_ReadOnly, (uint8_t*)&gDataCenter.FeatTemp,  sizeof(gDataCenter.FeatTemp)},
    {0x94, PS_CID_COMM_ReadOnly, (uint8_t*)&gDataCenter.FeatSOC,   sizeof(gDataCenter.FeatSOC)},
    {0x95, PS_CID_COMM_ReadOnly, (uint8_t*)&gDataCenter.FeatDiag,  sizeof(gDataCenter.FeatDiag)},
    {0x96, PS_CID_COMM_ReadOnly, (uint8_t*)&gDataCenter.FeatStat,  sizeof(gDataCenter.FeatStat)},
    {0xA1, PS_CID_COMM_ReadOnly, (uint8_t*)&gDataCenter.SoxIn,     sizeof(gDataCenter.SoxIn)},
    {0xA2, PS_CID_COMM_ReadOnly, (uint8_t*)&gDataCenter.SoxOut,    sizeof(gDataCenter.SoxOut)},
    {0xA3, PS_CID_COMM_ReadOnly, (uint8_t*)&gDataCenter.SoxMid,    sizeof(gDataCenter.SoxMid)},
    {0xA4, PS_CID_COMM_ReadOnly, (uint8_t*)&gDataCenter.SoxInit,   sizeof(gDataCenter.SoxInit)},
    {0xA5, PS_CID_COMM_ReadOnly, (uint8_t*)&gDataCenter.SoxStore,  sizeof(gDataCenter.SoxStore)},
    {0xC0, PS_CID_COMM_ReadOnly, (uint8_t*)(0x8001000),            64},
    {0xC4, PS_CID_COMM_ReadOnly, (uint8_t*)&csBootAppRunState,     1},
    {0x00, PS_CID_COMM_NULL,     NULL,                             0},
};

const tPS_CID_RegHook_t gPS_CID_RegHookRegister[] =
{
    {0x00, NULL, NULL, NULL, NULL},
};

#endif
