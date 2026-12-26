/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            ProjectConfig.h
 * @brief           None.
 * @details         no details
 * @attention       no attention
 * @author          zhuyongjun@depower.com.cn
 * @version         V2.00
 * @date            2024-02-15
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
#ifndef _PROJECTCONFIG_H_
#define _PROJECTCONFIG_H_

#include "n32l40x.h"
#include <stddef.h>

#include "MSP_INIT_LIST.h"

extern uint32_t (Load$$LR$$LR_IROM1$$Base);
extern uint32_t (Load$$LR$$LR_IROM1$$Length);
extern uint32_t (Load$$LR$$LR_IROM1$$Limit);

typedef struct
{
    void (*pHookFunction)(void);
    uint32_t Period;				// Polling cycle in milliseconds
    uint32_t TimeCount;
} tSoftTimerList_t;

/**********************************************************************************************/
//============================================================================
//                            宏函数定义
//============================================================================
//位操作
#define SETBIT(x, y)            ((x) |= (1 << (y)))
#define CLRBIT(x, y)            ((x) &= ~(1 << (y)))
#define GETBIT(x, y)            (((x) >> (y)) & 0x01)
#define WRTBIT(x, y, z)						((x) = (y << (z)))

#define SETBIT16(x, y)          ((x) |= ((u16)1 << (y)))
#define CLRBIT16(x, y)          ((x) &= ~((u16)1 << (y)))
#define GETBIT16(x, y)          (((x) >> (y)) & 0x0001)

#define SETBIT32(x, y)          ((x) |= ((u32)1 << (y)))
#define CLRBIT32(x, y)          ((x) &= ~((u32)1 << (y)))
#define GETBIT32(x, y)          (((x) >> (y)) & 0x00000001)
#define IsEqual(x, y)           ((x) == (y))
#define IsNotEqual(a,b)         ((a)!=(b))  //a不等于b返回1 否则返回0

#define IsInside(x1, x, x2)     (((x1) <= (x)) && ((x) <= (x2)))
/**********************************************************************************************/
/*!< Clock Configuration
 * N32L406 时钟源枚举 (与 system_n32l40x.c 中的 SetSysClock() 编译时分支保持一致):
 *   SYSCLK_USE_MSI     = 0 — MSI 内部中速振荡器
 *   SYSCLK_USE_HSI     = 1 — HSI 内部 16MHz 高速振荡器
 *   SYSCLK_USE_HSE     = 2 — HSE 外部高速晶振
 *   SYSCLK_USE_HSI_PLL = 3 — HSI 经 PLL 倍频
 *   SYSCLK_USE_HSE_PLL = 4 — HSE 经 PLL 倍频
 *
 * 主循环和 TIM 模块只依赖 SystemCoreClock 全局变量, 不直接读取这些宏.
 */
#define SYSCLK_USE_MSI     0
#define SYSCLK_USE_HSI     1
#define SYSCLK_USE_HSE     2
#define SYSCLK_USE_HSI_PLL 3
#define SYSCLK_USE_HSE_PLL 4

#define SYSCLK_FREQ 64000000               // 8MHz HSE through PLL, matching CMSIS and Keil
#define SYSCLK_SRC  SYSCLK_USE_HSE_PLL

#define FLASH_BOOT_ADDR_START 0x8000000
#define VECT_TAB_OFFSET (((uint32_t)&Load$$LR$$LR_IROM1$$Base) - FLASH_BOOT_ADDR_START)

/*******************************************************************************************************************
 * @brief      SoftTimer_Polling
 * @attention  SoftTimer轮询遍历函数.
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern void SoftTimer_Polling(tSoftTimerList_t* STL);

extern void delayus(uint32_t us);

// 裸机SysTick毫秒延时
extern void Delay_ms(uint32_t ms);

// 裸机SysTick滴答计数(毫秒) — 仅 ProjectConfig.c 内部使用, 外部模块用 sys_gettick()
extern volatile uint32_t gTickMs;

uint32_t sys_gettick(void);

#endif
