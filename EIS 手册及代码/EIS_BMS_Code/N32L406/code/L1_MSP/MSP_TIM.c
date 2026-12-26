/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            MSP_TIM.c
 * @brief           1ms硬件定时器, 驱动软件定时器注册表轮询; 同时提供1us自由运行计数器供MONITOR使用
 * @details         TIM4配置为自由运行1MHz计数器 (ARR=0xFFFF, PSC自适应SystemCoreClock/1MHz-1)
 *                  CC1输出比较模式产生1ms中断, 每次中断CC1+=1000, 调用SoftTimer_Polling
 *                  MONITOR模块可直接读取TIM4->CNT获得1us分辨率的时间戳 (16位回绕天然处理)
 *
 *                  优势: TIM1/TIM3全部释放给PWM使用, 仅占用TIM4一个定时器同时服务两个模块
 * @attention       no attention
 * @author          zhuyongjun@depower.com.cn
 * @version         V3.00
 * @date            2025-05-09
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#include "MSP_INIT_LIST.h"
#include "ProjectConfig.h"
#include "n32l40x_tim.h"
#include "n32l40x_rcc.h"
#include "misc.h"

const uint8_t gMspTIM_Ver = (3); /**< @brief 模块版本号 */

/**
 * @brief   外部定义的硬件定时器注册表(在main.c中定义)
 * @warning 注册表中的回调在中断上下文执行, 仅允许高实时性非阻塞操作
 */
extern tSoftTimerList_t gHardTimerList[];

/**
 * @brief   TIM4 CC1 1ms中断回调, 驱动硬件定时器注册表轮询
 * @warning 本函数运行在中断上下文! gHardTimerList中注册的回调也在此上下文执行,
 *          禁止进行硬件通信端口操作或阻塞任务
 */
void TIM_IRQ_Hook(void)
{
    SoftTimer_Polling(gHardTimerList);
}

/**
 * @brief   配置TIM4中断NVIC
 * @param   Cmd ENABLE或DISABLE
 */
static void MSP_TIM_NVIC_Config(FunctionalState Cmd)
{
    NVIC_InitType NVIC_InitStructure;

    NVIC_InitStructure.NVIC_IRQChannel                   = TIM4_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = Cmd;

    NVIC_Init(&NVIC_InitStructure);
}

/**
 * @brief   初始化TIM4: 自由运行1MHz计数器 + CC1输出比较1ms中断
 * @note    SYSCLK=64MHz时, TIM4时钟默认来自HCLK=64MHz
 *          预分频64-1=63, 1us/tick, ARR=0xFFFF自由运行
 *          CC1初始值1000, 每1000us(1ms)触发一次中断
 *          中断中CC1+=1000, 天然处理16位回绕
 *
 *          MONITOR模块可直接读取TIM4->CNT:
 *          Delta = (uint16_t)(当前CNT - 上次CNT), 天然处理16位回绕
 * @warning 必须在所有其他外设初始化完成后调用, 因为启动后中断立即触发,
 *          注册表回调可能依赖已初始化的外设
 */
void MSP_TIM_Init(void)
{
    TIM_TimeBaseInitType TIM_TimeBaseStructure;
    OCInitType           TIM_OCInitStructure;

    /* ---- 时钟使能 ---- */
    RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_TIM4, ENABLE);
    /* Restart from CNT=0 after Shutdown, including status and compare state. */
    TIM_DeInit(TIM4);
    NVIC_ClearPendingIRQ(TIM4_IRQn);

    /* ---- 时基: 自由运行1MHz, ARR=0xFFFF ---- */
    TIM_InitTimBaseStruct(&TIM_TimeBaseStructure);
    TIM_TimeBaseStructure.Period      = 0xFFFF;
    TIM_TimeBaseStructure.Prescaler   = 0;
    TIM_TimeBaseStructure.ClkDiv      = 0;
    TIM_TimeBaseStructure.CntMode     = TIM_CNT_MODE_UP;
    TIM_InitTimeBase(TIM4, &TIM_TimeBaseStructure);
    TIM_ConfigPrescaler(TIM4, SystemCoreClock / 1000000u - 1, TIM_PSC_RELOAD_MODE_IMMEDIATE);

    /* ---- CC1输出比较模式: 无引脚输出, 仅产生1ms中断 ---- */
    TIM_InitOcStruct(&TIM_OCInitStructure);
    TIM_OCInitStructure.OcMode      = TIM_OCMODE_ACTIVE;
    TIM_OCInitStructure.OutputState = TIM_OUTPUT_STATE_DISABLE;
    TIM_OCInitStructure.Pulse       = 1000;  /* 1ms = 1000us */
    TIM_OCInitStructure.OcPolarity  = TIM_OC_POLARITY_HIGH;
    TIM_InitOc1(TIM4, &TIM_OCInitStructure);

    /* ---- 使能CC1中断 + NVIC ---- */
    TIM_ConfigInt(TIM4, TIM_INT_CC1, ENABLE);
    MSP_TIM_NVIC_Config(ENABLE);

    /* ---- 启动TIM4 ---- */
    TIM_Enable(TIM4, ENABLE);
}

/**
 * @brief   停止TIM4硬件定时器
 */
void MSP_TIM_DeInit(void)
{
    TIM_ConfigInt(TIM4, TIM_INT_CC1, DISABLE);
    TIM_Enable(TIM4, DISABLE);
    MSP_TIM_NVIC_Config(DISABLE);
    TIM_ClrIntPendingBit(TIM4, TIM_INT_CC1);
    NVIC_ClearPendingIRQ(TIM4_IRQn);
    RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_TIM4, DISABLE);
}
