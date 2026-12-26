/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            MSP_FLASH.h
 * @brief           MCU internal Flash physical-address API.
 * @details         MSP_FLASH only exposes absolute-address operations. Logical partitions are owned by SSP_FLASHZONE.
 * @attention       Erase and write operations must only be called from task or main-loop context.
 * @author          zhuyongjun@depower.com.cn
 * @version         V3.00
 * @date            2026-05-28
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#ifndef _MSP_FLASH_H_
#define _MSP_FLASH_H_

#include <stdint.h>
#include "ProjectConfig.h"

/**
 * @brief   Write bytes to MCU internal Flash by absolute address.
 * @param   addr Absolute MCU Flash address.
 * @param   pData Source buffer.
 * @param   len Byte length.
 * @return  RT_EOK on success, otherwise RT_ERROR.
 * @note    The destination must be erased before rewriting 0 bits back to 1.
 */
extern rt_err_t MSP_FLASH_Write(uint32_t addr, const uint8_t *pData, uint32_t len);

/**
 * @brief   Read bytes from MCU internal Flash by absolute address.
 * @param   addr Absolute MCU Flash address.
 * @param   pData Destination buffer.
 * @param   len Byte length.
 * @return  RT_EOK on success, otherwise RT_ERROR.
 */
extern rt_err_t MSP_FLASH_Read(uint32_t addr, uint8_t *pData, uint32_t len);

/**
 * @brief   Erase MCU internal Flash pages by absolute address.
 * @param   addr Absolute MCU Flash address.
 * @param   len Byte length.
 * @return  RT_EOK on success, otherwise RT_ERROR.
 * @note    Address and length must be aligned to MSP_FLASH_PAGE_SIZE.
 */
extern rt_err_t MSP_FLASH_Erase(uint32_t addr, uint32_t len);

/**
 * @brief   Initialize MCU Flash for the standard FlashZone medium interface.
 * @return  0 on success, otherwise non-zero.
 */
extern int32_t MSP_FLASH_ZoneInit(void);

/**
 * @brief   Read MCU Flash through the standard FlashZone medium interface.
 * @param   addr Absolute MCU Flash address.
 * @param   data Destination buffer.
 * @param   len Byte length.
 * @return  0 on success, otherwise non-zero.
 */
extern int32_t MSP_FLASH_ZoneRead(uint32_t addr, uint8_t *data, uint32_t len);

/**
 * @brief   Write MCU Flash through the standard FlashZone medium interface.
 * @param   addr Absolute MCU Flash address.
 * @param   data Source buffer.
 * @param   len Byte length.
 * @return  0 on success, otherwise non-zero.
 */
extern int32_t MSP_FLASH_ZoneWrite(uint32_t addr, const uint8_t *data, uint32_t len);

/**
 * @brief   Erase MCU Flash through the standard FlashZone medium interface.
 * @param   addr Absolute MCU Flash address.
 * @param   len Byte length.
 * @return  0 on success, otherwise non-zero.
 */
extern int32_t MSP_FLASH_ZoneErase(uint32_t addr, uint32_t len);

#endif
