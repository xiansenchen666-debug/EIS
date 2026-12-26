/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            MSP_TIM.h
 * @brief           1ms硬件定时器(TIM4), 驱动软件定时器注册表轮询; CNT自由运行供MONITOR使用
 * @details         TIM4: 自由运行1MHz + CC1输出比较1ms中断
 * @attention       no attention
 * @author          zhuyongjun@depower.com.cn
 * @version         V3.00
 * @date            2025-05-09
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
#ifndef _MSP_TIM_H_
#define _MSP_TIM_H_

/**
 * @brief   TIM4 CC1中断回调钩子, 在MSP_TIM.c中实现
 * @warning 运行在中断上下文, 仅允许非阻塞高实时性操作
 */
extern void TIM_IRQ_Hook(void);

extern void MSP_TIM_Init(void);
extern void MSP_TIM_DeInit(void);

#endif
