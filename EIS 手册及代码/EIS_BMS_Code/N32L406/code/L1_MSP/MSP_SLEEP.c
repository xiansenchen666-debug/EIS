/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            MSP_SLEEP.c
 * @brief           N32L406 low-power sleep module.
 * @details         The V3 MSP sleep port uses LPTIM clocked by LSI as the timed wake source. LPTIM belongs to the
 *                  N32L406 retention domain and wakes STOP2 through EXTI line 24.
 * @attention       Call from thread/main context only. Make sure communication TX is idle before entering STOP2.
 * @author          zhuyongjun@depower.com.cn
 * @version         V3.00
 * @date            2026-06-05
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#include "MSP_INIT_LIST.h"
#include "ProjectConfig.h"
#include "n32l40x_lptim.h"
#include "n32l40x_pwr.h"
#include "n32l40x_rcc.h"
#include "n32l40x_exti.h"
#include "misc.h"

const uint8_t gMspSleep_Ver = (3);

#ifdef MSP_USED_MODULE_SLEEP

#define DBG_LEVEL DBG_INFO
#define DBG_SECTION_NAME "MSP_SLEEP"
#include <rtdbg.h>

#define SLEEP_LSI_FREQ_HZ              (32000UL)
#define SLEEP_LPTIM_PRESCALER         LPTIM_PRESCALER_DIV128
#define SLEEP_LPTIM_TICK_HZ           (SLEEP_LSI_FREQ_HZ / 128UL)
#define SLEEP_LPTIM_MAX_RELOAD        (0xFFFFUL)

__attribute__((weak)) void MSP_SLEEP_IRQHook(void) {}

/**
 * @brief   Configure LPTIM wake EXTI and NVIC.
 * @param   Cmd ENABLE or DISABLE.
 */
static void SLEEP_LPTIM_NVIC_Config(FunctionalState Cmd)
{
    EXTI_InitType EXTI_InitStructure;
    NVIC_InitType NVIC_InitStructure;

    EXTI_InitStruct(&EXTI_InitStructure);
    EXTI_ClrITPendBit(EXTI_LINE24);
    EXTI_InitStructure.EXTI_Line    = EXTI_LINE24;
    EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising;
    EXTI_InitStructure.EXTI_LineCmd = Cmd;
    EXTI_InitPeripheral(&EXTI_InitStructure);

    NVIC_InitStructure.NVIC_IRQChannel                   = LPTIM_WKUP_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1U;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 1U;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = Cmd;
    NVIC_Init(&NVIC_InitStructure);
}

/**
 * @brief   Restore core timing after STOP2 wakeup.
 */
static void SLEEP_WakeupRestoreClk(void)
{
    SystemCoreClockUpdate();
    SysTick_Config(SystemCoreClock / 1000U);
}

/**
 * @brief   Initialize LPTIM as the N32L406 STOP2 timed wake source.
 */
void MSP_SLEEP_Init(void)
{
    RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_PWR, ENABLE);
    RCC_EnableLsi(ENABLE);
    while (RCC_GetFlagStatus(RCC_CTRLSTS_FLAG_LSIRD) == RESET)
    {
    }

    SLEEP_LPTIM_NVIC_Config(ENABLE);
    RCC_ConfigLPTIMClk(RCC_LPTIMCLK_SRC_LSI);
    RCC_EnableRETPeriphClk(RCC_RET_PERIPH_LPTIM, ENABLE);

    LPTIM_Disable(LPTIM);
    LPTIM_DeInit(LPTIM);
    LPTIM_SetPrescaler(LPTIM, SLEEP_LPTIM_PRESCALER);
    LPTIM_ClearFLAG_ARRM(LPTIM);
    EXTI_ClrITPendBit(EXTI_LINE24);

    LOG_I("SLEEP init, LPTIM tick=%uHz", (unsigned)SLEEP_LPTIM_TICK_HZ);
}

/**
 * @brief   Enter STOP2 mode and wake after a second-level timeout.
 * @param   SleepSec Sleep duration in seconds.
 */
void MSP_SLEEP_Start(uint16_t SleepSec)
{
    uint32_t ticks;

    if (__get_IPSR() != 0U)
    {
        LOG_E("MSP_SLEEP_Start called from ISR!");
        return;
    }

    if (SleepSec == 0U)
    {
        SleepSec = 1U;
    }

    ticks = (uint32_t)SleepSec * SLEEP_LPTIM_TICK_HZ;
    if (ticks == 0U)
    {
        ticks = 1U;
    }
    if (ticks > SLEEP_LPTIM_MAX_RELOAD)
    {
        ticks = SLEEP_LPTIM_MAX_RELOAD;
    }

    LPTIM_DisableIT_ARRM(LPTIM);
    LPTIM_Disable(LPTIM);
    LPTIM_ClearFLAG_ARRM(LPTIM);
    EXTI_ClrITPendBit(EXTI_LINE24);

    LPTIM_SetPrescaler(LPTIM, SLEEP_LPTIM_PRESCALER);
    LPTIM_Enable(LPTIM);
    LPTIM_SetAutoReload(LPTIM, ticks - 1U);
    LPTIM_SetCompare(LPTIM, ticks - 1U);
    LPTIM_EnableIT_ARRM(LPTIM);
    LPTIM_StartCounter(LPTIM, LPTIM_OPERATING_MODE_ONESHOT);

    LOG_I("Sleep %u sec, ticks=%u", SleepSec, (unsigned)ticks);
    PWR_EnterSTOP2Mode(PWR_STOPENTRY_WFI, PWR_CTRL3_RAM1RET | PWR_CTRL3_RAM2RET);

    SLEEP_WakeupRestoreClk();
    LPTIM_DisableIT_ARRM(LPTIM);
    LPTIM_Disable(LPTIM);

    LOG_I("Wakeup, SYSCLK=%u", (unsigned)SystemCoreClock);
}

#endif
