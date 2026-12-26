/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            FSM_LIST.c
 * @brief           None.
 * @details         no details
 * @attention       no attention
 * @author          zhuyongjun@depower.com.cn
 * @version         V2.00
 * @date            2024-12-12
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#include "ProjectConfig.h"

#include "fsmkernel.h"
#include "fsmPowerOn.h"

/*
    状态机注册表.
*/
const tFsmFunctionList_t gFFL[FsmState_Sum] =
{
    FSM_DEF(PowerOn),
};

/*
    状态机定时触发任务表.
*/
const tFsmTimerTrigList_t gFTTL[FsmTimer_Sum] = 
{
    // 触发时间 触发事件 只触发单次标志 指定触发状态机(FsmState_Sum为全触发)
    {1000,Event_Delay_1s,true,FsmState_Sum},
    {10000,Event_Timer_10s,true,FsmState_Sum},
};
