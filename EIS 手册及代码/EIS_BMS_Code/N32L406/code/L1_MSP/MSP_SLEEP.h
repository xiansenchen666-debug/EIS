/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            MSP_SLEEP.h
 * @brief           N32L406 low-power sleep module. Uses LPTIM+LSI as the timed STOP2 wake source.
 * @attention       LPTIM wakes STOP2 through EXTI line 24. Call MSP_SLEEP_Start from main/thread context only.
 * @author          zhuyongjun@depower.com.cn
 * @version         V1.00
 * @date            2025-05-09
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
#ifndef _MSP_SLEEP_H_
#define _MSP_SLEEP_H_

#include "MSP_DEF.h"
#ifdef MSP_USED_MODULE_SLEEP

/*******************************************************************************************************************
 * @brief      MSP_SLEEP_Init
 * @attention  Initializes LSI, LPTIM wake EXTI and NVIC.
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern void MSP_SLEEP_Init(void);

/*******************************************************************************************************************
 * @brief      MSP_SLEEP_Start
 * @attention  Starts a second-level timed STOP2 sleep. Wakeup restores SysTick timing.
 * @param      SleepSec  休眠秒数 (1~65535)
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern void MSP_SLEEP_Start(uint16_t SleepSec);

/*******************************************************************************************************************
 * @brief      MSP_SLEEP_IRQHook
 * @attention  Weak hook called from LPTIM wake interrupt context.
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern void MSP_SLEEP_IRQHook(void);

#endif
#endif
