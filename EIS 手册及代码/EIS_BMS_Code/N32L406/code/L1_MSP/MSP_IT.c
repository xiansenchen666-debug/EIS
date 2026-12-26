/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            MSP_IT.c
 * @brief           None.
 * @details         MSP中断函数集中处理,此处放置无法lib封装的MCU中断函数入口.
 * @attention       no attention
 * @author          zhuyongjun@depower.com.cn
 * @version         V2.00
 * @date            2024-11-23
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#include "MSP_INIT_LIST.h"
#include "MSP_DEF.h"

#include "MSP_INT.h"
#include "MSP_TIM.h"
#include "MSP_UART.h"
#include "MSP_SLEEP.h"
#include "n32l40x_lptim.h"
#include "n32l40x_tim.h"
#include "n32l40x_exti.h"

const uint8_t gMspIT_Ver = (0); /**< @brief 模块版本号 */

#ifdef MSP_USED_MODULE_ADC
/** @brief ADC轮询模式, 无需中断处理 */
#endif

#ifdef MSP_USED_MODULE_INT
    
    
/**
 * @brief      N32L406 EXTI0 interrupt entry.
 */
void EXTI0_IRQHandler(void)
{
    MSP_INT_IRQHANDLER(0);
}

/**
 * @brief      N32L406 EXTI1 interrupt entry.
 */
void EXTI1_IRQHandler(void)
{
    MSP_INT_IRQHANDLER(1);
}

/**
 * @brief      N32L406 EXTI2 interrupt entry.
 */
void EXTI2_IRQHandler(void)
{
    MSP_INT_IRQHANDLER(2);
}

/**
 * @brief      N32L406 EXTI3 interrupt entry.
 */
void EXTI3_IRQHandler(void)
{
    MSP_INT_IRQHANDLER(3);
}

/**
 * @brief      N32L406 EXTI4 interrupt entry.
 */
void EXTI4_IRQHandler(void)
{
    MSP_INT_IRQHANDLER(4);
}

/**
 * @brief      N32L406 EXTI5~9 shared interrupt entry.
 */
void EXTI9_5_IRQHandler(void)
{
    MSP_INT_IRQHANDLER(5);
    MSP_INT_IRQHANDLER(6);
    MSP_INT_IRQHANDLER(7);
    MSP_INT_IRQHANDLER(8);
    MSP_INT_IRQHANDLER(9);
}

/**
 * @brief      N32L406 EXTI10~15 shared interrupt entry.
 */
void EXTI15_10_IRQHandler(void)
{
    MSP_INT_IRQHANDLER(10);
    MSP_INT_IRQHANDLER(11);
    MSP_INT_IRQHANDLER(12);
    MSP_INT_IRQHANDLER(13);
    MSP_INT_IRQHANDLER(14);
    MSP_INT_IRQHANDLER(15);
}

#endif


#if defined(MSP_USED_MODULE_SI2C)

#include "MSP_SI2C.h"

/*******************************************************************************************************************
 * @brief     I2C1 EV 从机中断入口
 * @note      N32L406 startup 向量表使用 I2C1_EV_IRQHandler.
 *******************************************************************************************************************/
void I2C1_EV_IRQHandler(void)
{
#if defined(MSP_USED_SI2C1)
    MSP_SI2C_EV_IRQHandler(0);
#endif
}

/*******************************************************************************************************************
 * @brief     I2C1 ER 从机中断入口
 *******************************************************************************************************************/
void I2C1_ER_IRQHandler(void)
{
#if defined(MSP_USED_SI2C1)
    MSP_SI2C_ER_IRQHandler(0);
#endif
}

/*******************************************************************************************************************
 * @brief     I2C2 EV 从机中断入口
 *******************************************************************************************************************/
void I2C2_EV_IRQHandler(void)
{
#if defined(MSP_USED_SI2C2)
    MSP_SI2C_EV_IRQHandler(1);
#endif
}

/*******************************************************************************************************************
 * @brief     I2C2 ER 从机中断入口
 *******************************************************************************************************************/
void I2C2_ER_IRQHandler(void)
{
#if defined(MSP_USED_SI2C2)
    MSP_SI2C_ER_IRQHandler(1);
#endif
}

#endif

#ifdef MSP_USED_MODULE_UART
/**
 * @brief           USART1 interrupt entry.
 */
void USART1_IRQHandler(void)
{
    MSP_UART_IRQHANDLER(gsUART_IRQIndex[0]);
}

/**
 * @brief           USART2 interrupt entry.
 */
void USART2_IRQHandler(void)
{
    MSP_UART_IRQHANDLER(gsUART_IRQIndex[1]);
}

/**
 * @brief           USART3 interrupt entry.
 */
void USART3_IRQHandler(void)
{
    MSP_UART_IRQHANDLER(gsUART_IRQIndex[2]);
}

/**
 * @brief           UART4 interrupt entry.
 */
void UART4_IRQHandler(void)
{
    MSP_UART_IRQHANDLER(gsUART_IRQIndex[3]);
}

/**
 * @brief           UART5 interrupt entry.
 */
void UART5_IRQHandler(void)
{
    MSP_UART_IRQHANDLER(gsUART_IRQIndex[4]);
}

#endif

#ifdef MSP_USED_MODULE_SLEEP
/**
 * @brief   LPTIM wake interrupt entry for STOP2 timed sleep.
 */
void LPTIM_WKUP_IRQHandler(void)
{
    if (LPTIM_IsActiveFlag_ARRM(LPTIM) != RESET)
    {
        LPTIM_ClearFLAG_ARRM(LPTIM);
        EXTI_ClrITPendBit(EXTI_LINE24);
        MSP_SLEEP_IRQHook();
    }
}
#endif

void TIM4_IRQHandler(void)
{
    if (TIM_GetIntStatus(TIM4, TIM_INT_CC1) != RESET)
    {
        /* CC1+=1000, 设置下次1ms比较值 (16位回绕天然处理) */
        TIM_SetCmp1(TIM4, TIM4->CCDAT1 + 1000);

        TIM_IRQ_Hook();
        TIM_ClrIntPendingBit(TIM4, TIM_INT_CC1);
    }
}

#ifdef MSP_USED_MODULE_SPI

#endif
