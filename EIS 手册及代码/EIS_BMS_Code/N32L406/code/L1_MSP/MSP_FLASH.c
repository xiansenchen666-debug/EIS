/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            MSP_FLASH.c
 * @brief           MCU internal Flash physical-address driver.
 * @details         This module does not own any logical partition table. All callers use absolute MCU Flash
 *                  addresses, and upper layers are responsible for partitioning.
 * @attention       Erase and write operations must only be called from task or main-loop context.
 * @author          zhuyongjun@depower.com.cn
 * @version         V3.00
 * @date            2026-05-28
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#include <string.h>
#include "ProjectConfig.h"
#include "MSP_DEF.h"
#include "MSP_FLASH.h"

#define DBG_LEVEL DBG_LOG
#define DBG_SECTION_NAME  "MSP_FLASH"
#include <rtdbg.h>

const uint8_t gMspFlash_Ver = (3U);

/**
 * @brief   Enter an MCU Flash erase/write critical section.
 * @return  Previous PRIMASK value.
 * @note    Internal Flash programming must not be interrupted by code fetched from the same Flash bank.
 */
static uint32_t MSP_FLASH_EnterCritical(void)
{
    uint32_t primask = __get_PRIMASK();

    __disable_irq();
    return primask;
}

/**
 * @brief  Leave an MCU Flash erase/write critical section.
 * @param  primask Previous PRIMASK value returned by MSP_FLASH_EnterCritical().
 */
static void MSP_FLASH_ExitCritical(uint32_t primask)
{
    if (primask == 0U)
    {
        __enable_irq();
    }
}

/**
 * @brief   Check whether an absolute MCU Flash byte range is valid.
 * @param   addr Absolute MCU Flash address.
 * @param   len Byte length.
 * @return  1 when the range is valid, otherwise 0.
 */
static uint8_t MSP_FLASH_IsRangeValid(uint32_t addr, uint32_t len)
{
    uint32_t offset;

    if (addr < FLASH_BASE)
    {
        return 0U;
    }

    offset = addr - FLASH_BASE;
    if (offset > MSP_FLASH_TOTAL_SIZE)
    {
        return 0U;
    }

    if (len > (MSP_FLASH_TOTAL_SIZE - offset))
    {
        return 0U;
    }

    return 1U;
}

/**
 * @brief   Write bytes to MCU internal Flash by absolute address.
 * @param   addr Absolute MCU Flash address.
 * @param   pData Source buffer.
 * @param   len Byte length.
 * @return  RT_EOK on success, otherwise RT_ERROR.
 * @note    The destination must be erased before rewriting 0 bits back to 1.
 */
rt_err_t MSP_FLASH_Write(uint32_t addr, const uint8_t *pData, uint32_t len)
{
    uint32_t cur;
    uint32_t end;
    uint32_t data;
    uint32_t i;
    uint32_t primask;
    rt_err_t result = RT_EOK;

    if (__get_IPSR() != 0U)
    {
        LOG_E("write called from ISR.");
        return RT_ERROR;
    }

    if ((pData == NULL) && (len > 0U))
    {
        return RT_ERROR;
    }

    if (MSP_FLASH_IsRangeValid(addr, len) == 0U)
    {
        return RT_ERROR;
    }

    if (len == 0U)
    {
        return RT_EOK;
    }

    cur = addr & ~0x03UL;
    end = (addr + len + 3U) & ~0x03UL;

    primask = MSP_FLASH_EnterCritical();
    FLASH_Unlock();
    while (cur < end)
    {
        data = *(uint32_t *)cur;
        for (i = 0U; i < sizeof(uint32_t); i++)
        {
            if (((cur + i) >= addr) && ((cur + i) < (addr + len)))
            {
                ((uint8_t *)&data)[i] = pData[(cur + i) - addr];
            }
        }

        if (FLASH_ProgramWord(cur, data) != FLASH_COMPL)
        {
            result = RT_ERROR;
            break;
        }
        cur += sizeof(uint32_t);
    }
    FLASH_Lock();
    MSP_FLASH_ExitCritical(primask);

    return result;
}

/**
 * @brief   Read bytes from MCU internal Flash by absolute address.
 * @param   addr Absolute MCU Flash address.
 * @param   pData Destination buffer.
 * @param   len Byte length.
 * @return  RT_EOK on success, otherwise RT_ERROR.
 */
rt_err_t MSP_FLASH_Read(uint32_t addr, uint8_t *pData, uint32_t len)
{
    if ((pData == NULL) && (len > 0U))
    {
        return RT_ERROR;
    }

    if (MSP_FLASH_IsRangeValid(addr, len) == 0U)
    {
        return RT_ERROR;
    }

    if (len == 0U)
    {
        return RT_EOK;
    }

    memcpy(pData, (const void *)addr, len);

    return RT_EOK;
}

/**
 * @brief   Erase MCU internal Flash pages by absolute address.
 * @param   addr Absolute MCU Flash address.
 * @param   len Byte length.
 * @return  RT_EOK on success, otherwise RT_ERROR.
 * @note    Address and length must be aligned to MSP_FLASH_PAGE_SIZE.
 */
rt_err_t MSP_FLASH_Erase(uint32_t addr, uint32_t len)
{
    uint32_t cur;
    uint32_t end;
    uint32_t primask;
    rt_err_t result = RT_EOK;

    if (__get_IPSR() != 0U)
    {
        LOG_E("erase called from ISR.");
        return RT_ERROR;
    }

    if (MSP_FLASH_IsRangeValid(addr, len) == 0U)
    {
        return RT_ERROR;
    }

    if (((addr % MSP_FLASH_PAGE_SIZE) != 0U) || ((len % MSP_FLASH_PAGE_SIZE) != 0U))
    {
        return RT_ERROR;
    }

    if (len == 0U)
    {
        return RT_EOK;
    }

    cur = addr;
    end = addr + len;

    primask = MSP_FLASH_EnterCritical();
    FLASH_Unlock();
    while (cur < end)
    {
        if (FLASH_EraseOnePage(cur) != FLASH_COMPL)
        {
            result = RT_ERROR;
            break;
        }
        cur += MSP_FLASH_PAGE_SIZE;
    }
    FLASH_Lock();
    MSP_FLASH_ExitCritical(primask);

    return result;
}

/**
 * @brief   Initialize MCU Flash for the standard FlashZone medium interface.
 * @return  0 on success.
 */
int32_t MSP_FLASH_ZoneInit(void)
{
    return 0;
}

/**
 * @brief   Read MCU Flash through the standard FlashZone medium interface.
 * @param   addr Absolute MCU Flash address.
 * @param   data Destination buffer.
 * @param   len Byte length.
 * @return  0 on success, otherwise -1.
 */
int32_t MSP_FLASH_ZoneRead(uint32_t addr, uint8_t *data, uint32_t len)
{
    return (MSP_FLASH_Read(addr, data, len) == RT_EOK) ? 0 : -1;
}

/**
 * @brief   Write MCU Flash through the standard FlashZone medium interface.
 * @param   addr Absolute MCU Flash address.
 * @param   data Source buffer.
 * @param   len Byte length.
 * @return  0 on success, otherwise -1.
 */
int32_t MSP_FLASH_ZoneWrite(uint32_t addr, const uint8_t *data, uint32_t len)
{
    return (MSP_FLASH_Write(addr, data, len) == RT_EOK) ? 0 : -1;
}

/**
 * @brief   Erase MCU Flash through the standard FlashZone medium interface.
 * @param   addr Absolute MCU Flash address.
 * @param   len Byte length.
 * @return  0 on success, otherwise -1.
 */
int32_t MSP_FLASH_ZoneErase(uint32_t addr, uint32_t len)
{
    return (MSP_FLASH_Erase(addr, len) == RT_EOK) ? 0 : -1;
}
