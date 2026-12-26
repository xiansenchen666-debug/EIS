/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            SSP_INIT_LIST.h
 * @brief           None.
 * @details         no details
 * @attention       no attention
 * @author          zhuyongjun@depower.com.cn
 * @version         V2.00
 * @date            2024-02-23
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
#ifndef __SSP_INIT_LIST__
#define __SSP_INIT_LIST__

#include "n32l40x.h"

#include "SSP_DEF.h"
#include "SSP_TYPE.h"

typedef enum
{
    eSSP_DIAGNOSE_CELL_OV = 0,
    eSSP_DIAGNOSE_CELL_UV,
    eSSP_DIAGNOSE_CHG_OC1,
    eSSP_DIAGNOSE_DSG_OC1,
    eSSP_DIAGNOSE_DSG_OC2,
    eSSP_DIAGNOSE_SHORT,
    eSSP_DIAGNOSE_CHG_HT1,
    eSSP_DIAGNOSE_CHG_LT1,
    eSSP_DIAGNOSE_DSG_HT1,
    eSSP_DIAGNOSE_HW_OT2,
    eSSP_DIAGNOSE_DSG_LT1,
    eSSP_DIAGNOSE_MAX,
}eSSP_DIAGNOSE_ENUM;

#ifdef SSP_USED_MODULE_FLASHZONE
/**
 * @brief   Unified FlashZone partition indexes.
 */
typedef enum
{
    eSSP_FLASHZONE_PART_LOOP_SN=0,
    eSSP_FLASHZONE_PART_DIRECT_EXT,
    eSSP_FLASHZONE_PARTITION_MAX,
} eSSP_FLASHZONE_PARTITION_ENUM;
#endif

extern const tDiagnoseList_t gSSP_DIAGNOSE_PL[eSSP_DIAGNOSE_MAX];
#ifdef SSP_USED_MODULE_FLASHZONE
extern const tSSP_FLASHZONE_Medium_t gSSP_FLASHZONE_MediumList[eSSP_FLASHZONE_MEDIUM_MAX];
extern const tSSP_FLASHZONE_Partition_t gSSP_FLASHZONE_PartitionList[eSSP_FLASHZONE_PARTITION_MAX];
#endif

#endif
