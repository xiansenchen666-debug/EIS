/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            ProjectConfig.c
 * @brief           None.
 * @details         产品相关功能函数
 * @attention       no attention
 * @author          zhuyongjun@depower.com.cn
 * @version         V2.00
 * @date            2024-02-15
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
#include "n32l40x.h"
#include "ProjectConfig.h"
#include "SSP_EIS.h"

// 裸机SysTick滴答计数(毫秒)
volatile uint32_t gTickMs = 0;

void SysTick_Handler(void)
{
    gTickMs++;
}

/*******************************************************************************************************************
 * @brief      sys_gettick
 * @attention  获取系统滴答计数(毫秒), 封装 gTickMs 供跨平台模块使用.
 *******************************************************************************************************************/
uint32_t sys_gettick(void)
{
    return gTickMs;
}

/*******************************************************************************************************************
 * @brief      SoftTimer_Polling
 * @attention  SoftTimer轮询遍历函数.
 * @author     zhuyongjun
 *******************************************************************************************************************/
void SoftTimer_Polling(tSoftTimerList_t* STL)
{
    uint8_t i;
    
    for (i = 0; ; i++)
    {
        /* Stop immediately, including later entries of the current pass. */
        if (SSP_EIS_IsShutdownPending())
        {
            return;
        }
        // 轮询到哨兵值退出遍历
        if (STL[i].pHookFunction == NULL)
        {
            break;
        }
        
        if ((gTickMs - STL[i].TimeCount) >= STL[i].Period)
        {
            STL[i].pHookFunction();
            STL[i].TimeCount += STL[i].Period;
        }

        if ((gTickMs - STL[i].TimeCount) >= 3 * STL[i].Period)
        {
            STL[i].TimeCount = gTickMs - 2 * STL[i].Period;
        }
    }
}

/* DWT provides the primary microsecond timebase. SysTick and a conservative
 * core-cycle loop keep the API usable if the cycle counter is unavailable.
 */
#define DELAY_MAX_DWT_CYCLES (0x7FFFFFFFu)

static uint8_t ProjectConfig_DwtEnable(void)
{
#if defined(DWT) && defined(DWT_CTRL_CYCCNTENA_Msk) && defined(DWT_CTRL_NOCYCCNT_Msk) && \
    defined(CoreDebug) && defined(CoreDebug_DEMCR_TRCENA_Msk)
    uint32_t start;

    if ((DWT->CTRL & DWT_CTRL_NOCYCCNT_Msk) != 0u)
    {
        return 0u;
    }

    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    __DSB();
    __ISB();

    start = DWT->CYCCNT;
    __NOP();
    __NOP();
    __NOP();
    __NOP();

    return (DWT->CYCCNT != start) ? 1u : 0u;
#else
    return 0u;
#endif
}

static void ProjectConfig_DelayDwtCycles(uint32_t cycles)
{
    uint32_t start = DWT->CYCCNT;

    /* Unsigned subtraction keeps this valid when CYCCNT wraps once. */
    while ((uint32_t)(DWT->CYCCNT - start) < cycles)
    {
    }
}

static void ProjectConfig_DelaySysTickCycles(uint32_t cycles)
{
    uint32_t reload = SysTick->LOAD + 1u;
    uint32_t previous = SysTick->VAL;

    while (cycles > 0u)
    {
        uint32_t current = SysTick->VAL;
        uint32_t elapsed;

        if (previous >= current)
        {
            elapsed = previous - current;
        }
        else
        {
            elapsed = previous + (reload - current);
        }

        if (elapsed != 0u)
        {
            if (elapsed >= cycles)
            {
                break;
            }
            cycles -= elapsed;
            previous = current;
        }
    }
}

static void ProjectConfig_DelayFallbackCycles(uint32_t cycles)
{
    /* Conservative last resort. Loop overhead makes this no shorter than the
     * requested number of core cycles on Cortex-M4.
     */
    while (cycles-- > 0u)
    {
        __NOP();
    }
}

void delayus(uint32_t us)
{
    uint32_t cycles_per_us;
    uint32_t max_chunk_us;
    uint8_t dwt_available;
    uint8_t systick_available;

    if (us == 0u)
    {
        return;
    }

    /* Round up so a non-integral fallback clock never shortens the delay. */
    cycles_per_us = (SystemCoreClock + 999999u) / 1000000u;
    if (cycles_per_us == 0u)
    {
        cycles_per_us = 1u;
    }

    max_chunk_us = DELAY_MAX_DWT_CYCLES / cycles_per_us;
    if (max_chunk_us == 0u)
    {
        max_chunk_us = 1u;
    }

    dwt_available = ProjectConfig_DwtEnable();
    systick_available = (((SysTick->CTRL & SysTick_CTRL_ENABLE_Msk) != 0u) &&
                         ((SysTick->LOAD + 1u) != 0u)) ? 1u : 0u;

    while (us > 0u)
    {
        uint32_t chunk_us = (us > max_chunk_us) ? max_chunk_us : us;
        uint32_t cycles = chunk_us * cycles_per_us;

        if (dwt_available != 0u)
        {
            ProjectConfig_DelayDwtCycles(cycles);
        }
        else if (systick_available != 0u)
        {
            ProjectConfig_DelaySysTickCycles(cycles);
        }
        else
        {
            ProjectConfig_DelayFallbackCycles(cycles);
        }

        us -= chunk_us;
    }
}

void DEVICE_DELAY_US(uint32_t us)
{
    delayus(us);
}

// 毫秒级延时(基于SysTick)
void Delay_ms(uint32_t ms)
{
    uint32_t start = gTickMs;
    while ((gTickMs - start) < ms);
}
