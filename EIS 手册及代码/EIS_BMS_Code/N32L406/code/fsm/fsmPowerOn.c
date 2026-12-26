/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            fsmPowerOn.c
 * @brief           None.
 * @details         no details
 * @attention       no attention
 * @author          zhuyongjun@depower.com.cn
 * @version         V2.00
 * @date            2024-02-14
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#include "ProjectConfig.h"
#include "fsmkernel.h"
#include "fsmPowerOn.h"

#include "MSP_SYS.h"
#include "MSP_PWM.h"
#include "MSP_GPIO.h"

#define DBG_LEVEL DBG_INFO
#define DBG_SECTION_NAME  "fsmPowerOn"
#include <rtdbg.h>

extern uint32_t SystemCoreClock;

void fsmPowerOn_Entry(void)
{
    /** @brief 打印系统主频及FLASH使用区域、校验等信息 */
    LOG_I("\n\n\n*    BMSSP - V2.0    *\n\n\n");
    LOG_I("system freq:%d\n", SystemCoreClock);
    LOG_I("rom Base:0x%08x\n", ((uint32_t)&Load$$LR$$LR_IROM1$$Base));
    LOG_I("rom Length:0x%08x\n", ((uint32_t)&Load$$LR$$LR_IROM1$$Length));
}

void fsmPowerOn_Exit(void)
{
    
}

void fsmPowerOn_Run(unsigned char event)
{
    switch (event)
    {
        case Event_Delay_1s:
        {
            LOG_I("Event_Delay_1s");
        }
        break;
        
        case Event_Timer_10s:
            LOG_I("Event_Timer_10s");
            
        break;

        case Event_Protect_Enter:
            LOG_I("Event_Protect_Enter");
        break;

        case Event_Protect_Release:
            LOG_I("Event_Protect_Release");
        break;
        
        default:
        {
        }
        break;
    }
}
