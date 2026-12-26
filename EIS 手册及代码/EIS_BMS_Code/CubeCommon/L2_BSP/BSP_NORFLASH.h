/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            BSP_NORFLASH.h
 * @brief           Common SPI NOR Flash public API.
 * @details         Only model read, erase, data read and data write APIs are exposed to the application layer.
 * @author          zhuyongjun@depower.com.cn
 * @version         V1.00
 * @date            2026-05-19
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
#ifndef _BSP_NORFLASH_H_
#define _BSP_NORFLASH_H_

#include <stdbool.h>
#include <stdint.h>
#include "BSP_DEF.h"
#include "BSP_NORFLASH_TYPE.h"

#ifdef BSP_USED_MODULE_NORFLASH

/**
 * @brief   Initialize NOR Flash BSP and verify the configured device.
 * @return  true on success, false on SPI failure or unexpected JEDEC ID.
 * @note    The used SPI enum is owned by BSP_NORFLASH_USED_SPI in BSP_DEF.h.
 */
extern bool BSP_NORFLASH_Init(void);

/**
 * @brief   Read JEDEC manufacturer/type/capacity ID.
 * @return  24-bit JEDEC ID in bits [23:0], or BSP_NORFLASH_INVALID_ID on SPI failure.
 */
extern uint32_t BSP_NORFLASH_ReadModel(void);

/**
 * @brief   Erase NOR Flash sectors that cover the selected address range.
 * @param   addr  Start address in NOR Flash.
 * @param   len   Byte length to erase.
 * @return  true on success, false on SPI timeout or program/erase timeout.
 */
extern bool BSP_NORFLASH_Erase(uint32_t addr, uint32_t len);

/**
 * @brief   Read bytes from NOR Flash.
 * @param   addr  Start address in NOR Flash.
 * @param   data  Destination buffer.
 * @param   len   Number of bytes to read.
 * @return  true on success, false on invalid parameter or SPI timeout.
 */
extern bool BSP_NORFLASH_ReadData(uint32_t addr, uint8_t* data, uint32_t len);

/**
 * @brief   Program bytes to NOR Flash.
 * @param   addr  Start address in NOR Flash.
 * @param   data  Source buffer.
 * @param   len   Number of bytes to write.
 * @return  true on success, false on invalid parameter, SPI timeout or program timeout.
 * @note    NOR Flash programming only changes bits from 1 to 0. Erase the destination sector before rewriting data.
 */
extern bool BSP_NORFLASH_WriteData(uint32_t addr, const uint8_t* data, uint32_t len);

/**
 * @brief   Initialize NOR Flash for the standard FlashZone medium interface.
 * @return  0 on success, otherwise non-zero.
 */
extern int32_t BSP_NORFLASH_ZoneInit(void);

/**
 * @brief   Read NOR Flash through the standard FlashZone medium interface.
 * @param   addr NOR Flash chip offset.
 * @param   data Destination buffer.
 * @param   len Byte length.
 * @return  0 on success, otherwise non-zero.
 */
extern int32_t BSP_NORFLASH_ZoneRead(uint32_t addr, uint8_t *data, uint32_t len);

/**
 * @brief   Write NOR Flash through the standard FlashZone medium interface.
 * @param   addr NOR Flash chip offset.
 * @param   data Source buffer.
 * @param   len Byte length.
 * @return  0 on success, otherwise non-zero.
 */
extern int32_t BSP_NORFLASH_ZoneWrite(uint32_t addr, const uint8_t *data, uint32_t len);

/**
 * @brief   Erase NOR Flash through the standard FlashZone medium interface.
 * @param   addr NOR Flash chip offset.
 * @param   len Byte length.
 * @return  0 on success, otherwise non-zero.
 */
extern int32_t BSP_NORFLASH_ZoneErase(uint32_t addr, uint32_t len);

#endif
#endif
