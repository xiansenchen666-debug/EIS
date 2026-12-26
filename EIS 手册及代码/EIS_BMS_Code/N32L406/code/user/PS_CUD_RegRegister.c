/************************************** (C) Copyright 2022-2025 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            PS_CUD_RegRegister.c
 * @brief           N32L406 CUD 协议寄存器映射表 (闭环测试版)
 * @details         仅提供最小寄存器映射用于 UART 闭环测试验证.
 * @author          zhuyongjun@depower.com.cn
 * @version         V1.00
 * @date            2026-06-08
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#include "PS_CUD.h"

#ifdef PS_USED_PROTOCOL_CUD

/* 寄存器表已集中迁移到 code/list/SSP_INIT_LIST.c；本文件仅保留运行时间数据源。 */
uint32_t gPS_CUD_UptimeSeconds;

/**
 * @brief   上电时间更新回调 (由 gsSTL 每秒调用).
 */
void PS_CUD_Test_Tick(void)
{
    gPS_CUD_UptimeSeconds++;
}

#endif
