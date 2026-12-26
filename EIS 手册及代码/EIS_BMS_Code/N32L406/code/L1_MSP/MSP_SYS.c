/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            MSP_SYS.c
 * @brief           None.
 * @details         no details
 * @attention       no attention
 * @author          zhuyongjun@depower.com.cn
 * @version         V2.00
 * @date            2024-12-06
 * @copyright       DE.POWER
 * *****************************************************************************************************************/


#include "ProjectConfig.h"
#include "MSP_CRC.h"

#define DBG_LEVEL DBG_INFO
#define DBG_SECTION_NAME  "SYS"
#include <rtdbg.h>

const uint8_t gMspSYS_Ver = (0);// 模块版本号

/*******************************************************************************************************************
 * @brief      MSP_SYS_MovingAverage
 * @attention  移动平均法取平均值,去掉最大2个和最小2个值.
 * @author     zhuyongjun
 *******************************************************************************************************************/
uint16_t MSP_SYS_MovingAverage(uint16_t *array, uint16_t size, uint16_t newElement) 
{
    uint16_t min = 0xFFFF, max = 0;
    uint16_t min2 = 0xFFFF, max2 = 0;
    uint32_t sum = 0;
    uint16_t i;

    if ((array == 0) || (size <= 4u))
    {
        return 0u;
    }

    // 对数组进行位移操作
    for (i = 0; i < size - 1; i++) 
    {
        array[i] = array[i+1];
    }

    // 将新元素写入末尾
    array[size-1] = newElement;

    // 找出最大值，最小值和总和
    for(i = 0; i < size; i++) 
    {
        sum = sum + array[i];
        if(array[i] < min) 
        {
            min2 = min;
            min = array[i];
        }
        else if(array[i] < min2)
        {
            min2 = array[i];
        }
        
        if(array[i] > max) 
        {
            max2 = max;
            max = array[i];
        }
        else if(array[i] > max2) 
        {
            max2 = array[i];
        }
    }

    // 过滤最大最小值并取平均值
    sum = sum - min - max - min2 - max2;
    return (uint16_t)(sum / (size - 4u));
}

/*******************************************************************************************************************
 * @brief      MSP_SYS_ResetReason
 * @attention  打印系统上次复位原因,此后清除标志.
 * @author     zhuyongjun
 *******************************************************************************************************************/
static uint32_t gsMSP_SYS_ResetReason = 0;
void MSP_SYS_ResetReason(void)
{
    if (RCC_GetFlagStatus(RCC_CTRLSTS_FLAG_IWDGRSTF) == SET)
    {
        gsMSP_SYS_ResetReason |= 0x01;
        LOG_I("IWDG RESET!");
    }
    if (RCC_GetFlagStatus(RCC_CTRLSTS_FLAG_PINRSTF) == SET)
    {
        gsMSP_SYS_ResetReason |= 0x02;
        LOG_I("PIN RESET!");
    }
    if (RCC_GetFlagStatus(RCC_CTRLSTS_FLAG_LPWRRSTF) == SET)
    {
        gsMSP_SYS_ResetReason |= 0x04;
        LOG_I("LPWR RESET!");
    }
    if (RCC_GetFlagStatus(RCC_CTRLSTS_FLAG_SFTRSTF) == SET)
    {
        gsMSP_SYS_ResetReason |= 0x08;
        LOG_I("SOFTWARE RESET!");
    }
    if (RCC_GetFlagStatus(RCC_CTRLSTS_FLAG_PORRSTF) == SET)
    {
        gsMSP_SYS_ResetReason |= 0x10;
        LOG_I("POR RESET!");
    }
#ifdef RCC_CTRLSTS_FLAG_RMRSTF
    if (RCC_GetFlagStatus(RCC_CTRLSTS_FLAG_RMRSTF) == SET)
    {
        gsMSP_SYS_ResetReason |= 0x20;
        LOG_I("RM RESET!");
    }
#endif
    if (RCC_GetFlagStatus(RCC_CTRLSTS_FLAG_RAMRSTF) == SET)
    {
        gsMSP_SYS_ResetReason |= 0x40;
        LOG_I("RAM RESET!");
    }
    if (RCC_GetFlagStatus(RCC_CTRLSTS_FLAG_MMURSTF) == SET)
    {
        gsMSP_SYS_ResetReason |= 0x80;
        LOG_I("MMU RESET!");
    }
#ifdef RCC_CTRLSTS_FLAG_EMCGBNRSTF
    if (RCC_GetFlagStatus(RCC_CTRLSTS_FLAG_EMCGBNRSTF) == SET)
    {
        gsMSP_SYS_ResetReason |= 0x100;
        LOG_I("EMCGBN RESET!");
    }
#endif
#ifdef RCC_CTRLSTS_FLAG_EMCGBRSTF
    if (RCC_GetFlagStatus(RCC_CTRLSTS_FLAG_EMCGBRSTF) == SET)
    {
        gsMSP_SYS_ResetReason |= 0x200;
        LOG_I("EMCGBR RESET!");
    }
#endif
#ifdef RCC_CTRLSTS_FLAG_EMCCLPRSTF
    if (RCC_GetFlagStatus(RCC_CTRLSTS_FLAG_EMCCLPRSTF) == SET)
    {
        gsMSP_SYS_ResetReason |= 0x400;
        LOG_I("EMCCLP RESET!");
    }
#endif
    RCC_ClrFlag();
}

/*******************************************************************************************************************
 * @brief      MSP_SYS_GetResetReason
 * @attention  获取系统上次复位原因,此后清除标志.
 * @author     zhuyongjun
 *******************************************************************************************************************/
uint32_t MSP_SYS_GetResetReason(void)
{
    return gsMSP_SYS_ResetReason;
}
