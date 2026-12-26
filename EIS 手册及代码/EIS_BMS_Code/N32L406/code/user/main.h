/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            main.h
 * @brief           None.
 * @details         no details
 * @attention       no attention
 * @author          zhuyongjun@depower.com.cn
 * @version         V2.00
 * @date            2024-07-03
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
#ifndef __MAIN_H__
#define __MAIN_H__

#include "n32l40x.h"

#define MAIN_TIMER_INTERVAL (1)

/*
 * 对外发布版本。CUD 只提供两个独立寄存器：
 *   0x70：硬件版本
 *   0x71：软件版本
 */
#define EIS_VERSION_TEXT_LENGTH 7u
#define EIS_HARDWARE_VERSION    "V1.0.0"
#define EIS_SOFTWARE_VERSION    "V1.1.21"

typedef enum __attribute__((packed))
{
    eMCUChip_n32g033 = 0,
    eMCUChip_N32L406 = 1,
    eMCUChip_HC32L021 = 2,
    eMCUChip_HK32L010 = 3,
    eMCUChip_HK32L08x = 4,
    eMCUChip_N32G033 = 5,
}eMCUChip_t;

#pragma pack(1)
typedef struct
{
    uint32_t app_binlen;
    char inner_version[32];
    char productmodel[16];
    eMCUChip_t MCUType;
		uint32_t app_binstartaddr;
    char rev[7];
}sAPPInfo_t;
#pragma pack()

extern const volatile sAPPInfo_t gAppInfo;
extern const char gEIS_HardwareVersion[EIS_VERSION_TEXT_LENGTH];
extern const char gEIS_SoftwareVersion[EIS_VERSION_TEXT_LENGTH];

#endif
