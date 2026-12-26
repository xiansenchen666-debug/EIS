/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            MSP_PWM.h
 * @brief           PWM模块 — 基于TIM1/TIM3的PWM输出驱动
 * @details         N32G033 PWM只能使用TIM1(高级,7通道)和TIM3(通用,4通道)
 *                  TIM4已被MSP_TIM占用(1ms中断+MONITOR计数)
 *                  TIM6已被MSP_SLEEP占用(低功耗唤醒)
 *                  Init中内含防呆校验, 非TIM1/TIM3会断言报错
 *                  UPIL_DEF只需7项参数: port, pin, af, tim(1或3), channel(1~4), freq, duty
 * @attention       版本4: 精简UPIL_DEF, 移除函数指针/RCC宏/输出使能
 * @author          zhuyongjun@depower.com.cn
 * @version         V4.00
 * @date            2025-05-09
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
#ifndef _MSP_PWM_H_
#define _MSP_PWM_H_

#include "MSP_DEF.h"
#ifdef MSP_USED_MODULE_PWM

/*******************************************************************************************************************
 * @brief           MSP_PWM_SetDuty
 * @attention       PWM 按通道设置占空比(0~MSP_PWM_DUTY_MAX).
 * @author          zhuyongjun
 *******************************************************************************************************************/
extern void MSP_PWM_SetDuty(eMSP_PWM_ENUM UserPWM,int16_t duty);

/*******************************************************************************************************************
 * @brief           MSP_PWM_GetDuty
 * @attention       PWM 按通道获取当前占空比.
 * @author          zhuyongjun
 *******************************************************************************************************************/
extern uint16_t MSP_PWM_GetDuty(eMSP_PWM_ENUM UserPWM);

/*******************************************************************************************************************
 * @brief           MSP_PWM_SetFreq
 * @attention       PWM 设置频率(MSP_PWM_FREQ_LOW ~ MSP_PWM_FREQ_HIGH).
 * @author          zhuyongjun
 *******************************************************************************************************************/
extern void MSP_PWM_SetFreq(eMSP_PWM_ENUM UserPWM , uint32_t freq);

/*******************************************************************************************************************
 * @brief           MSP_PWM_GetFreq
 * @attention       PWM 按通道获取当前频率.
 * @author          zhuyongjun
 *******************************************************************************************************************/
extern uint32_t MSP_PWM_GetFreq(eMSP_PWM_ENUM UserPWM);

/*******************************************************************************************************************
 * @brief      MSP_PWM_Init
 * @attention  用户PWM初始化. 内含TIM防呆: 仅允许TIM1/TIM3.
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern void MSP_PWM_Init(void);

/*******************************************************************************************************************
 * @brief      MSP_PWM_DeInit
 * @attention  用户PWM反初始化.
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern void MSP_PWM_DeInit(void);


#endif
#endif
