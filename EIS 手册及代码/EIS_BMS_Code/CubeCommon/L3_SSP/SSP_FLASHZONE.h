/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            SSP_FLASHZONE.h
 * @brief           Unified FlashZone partition and LoopLite storage interface.
 * @details         Provides compact fixed-length loop-history APIs and offset based Direct partition APIs.
 * @attention       Erase and write operations must only be called from task or main-loop context.
 * @author          Codex
 * @version         V1.10
 * @date            2026-05-29
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#ifndef __SSP_FLASHZONE_H__
#define __SSP_FLASHZONE_H__

#include <stdbool.h>
#include "LoopLite.h"
#include "SSP_INIT_LIST.h"

#ifdef SSP_USED_MODULE_FLASHZONE

/**
 * @typedef tSSP_FLASHZONE_CRC16Func
 * @brief   LoopLite CRC16 callback type.
 * @param   init Initial CRC value.
 * @param   data Input data pointer.
 * @param   len Input data byte length.
 * @return  CRC16 value.
 */
typedef tLOOPLITE_CRC16Func tSSP_FLASHZONE_CRC16Func;

/**
 * @typedef tSSP_FLASHZONE_LockFunc
 * @brief   LoopLite partition lock callback type.
 * @param   user User pointer passed by FlashZone. It points to the partition enum storage.
 */
typedef tLOOPLITE_LockFunc tSSP_FLASHZONE_LockFunc;

/**
 * @brief   Replace the LoopLite CRC16 callback.
 * @param   func Callback with the same signature as MSP_CRC_16_XMODEM.
 * @note    The default callback is MSP_CRC_16_XMODEM. Call this before SSP_FLASHZONE_Init when reusing a protocol CRC.
 */
extern void SSP_FLASHZONE_SetCRC16Func(tSSP_FLASHZONE_CRC16Func func);

/**
 * @brief   Set optional lock callbacks for one LoopLite partition.
 * @param   partition FlashZone partition enum. The selected partition must use eSSP_FLASHZONE_USAGE_LOOP.
 * @param   lock Lock callback. It may be NULL when no lock is required.
 * @param   unlock Unlock callback. It may be NULL only when lock is also NULL.
 * @return  RT_EOK on success, otherwise RT_ERROR.
 * @note    Use a task-level mutex when the same partition may be accessed by multiple tasks. Do not call Flash erase
 *          or write APIs from ISR context.
 */
extern rt_err_t SSP_FLASHZONE_SetLockFunc(eSSP_FLASHZONE_PARTITION_ENUM partition,
                                          tSSP_FLASHZONE_LockFunc lock,
                                          tSSP_FLASHZONE_LockFunc unlock);

/**
 * @brief   Initialize and validate all FlashZone partitions, then scan LoopLite partitions.
 * @return  RT_EOK on success, otherwise RT_ERROR.
 */
extern rt_err_t SSP_FLASHZONE_Init(void);

/**
 * @brief   Read raw bytes from a FlashZone partition.
 * @param   partition FlashZone partition enum.
 * @param   offset Byte offset from the partition start.
 * @param   data Destination buffer.
 * @param   len Byte length.
 * @return  RT_EOK on success, otherwise RT_ERROR.
 * @note    This API is intended for Direct partitions such as external firmware cache and low-level maintenance.
 */
extern rt_err_t SSP_FLASHZONE_DirectRead(eSSP_FLASHZONE_PARTITION_ENUM partition,
                                         uint32_t offset,
                                         uint8_t *data,
                                         uint32_t len);

/**
 * @brief   Write raw bytes to a FlashZone partition.
 * @param   partition FlashZone partition enum.
 * @param   offset Byte offset from the partition start.
 * @param   data Source buffer.
 * @param   len Byte length.
 * @return  RT_EOK on success, otherwise RT_ERROR.
 * @note    The destination must be erased before rewriting 0 bits back to 1. Application code should use it only for
 *          Direct partitions.
 */
extern rt_err_t SSP_FLASHZONE_DirectWrite(eSSP_FLASHZONE_PARTITION_ENUM partition,
                                          uint32_t offset,
                                          const uint8_t *data,
                                          uint32_t len);

/**
 * @brief   Erase a unit-aligned range inside a FlashZone partition.
 * @param   partition FlashZone partition enum.
 * @param   offset Byte offset from the partition start.
 * @param   len Byte length.
 * @return  RT_EOK on success, otherwise RT_ERROR.
 * @note    Offset and length must align to the partition unit size.
 */
extern rt_err_t SSP_FLASHZONE_DirectErase(eSSP_FLASHZONE_PARTITION_ENUM partition, uint32_t offset, uint32_t len);

/**
 * @brief   Get the total byte size of a FlashZone partition.
 * @param   partition FlashZone partition enum.
 * @return  Partition size in bytes, or 0 on invalid partition.
 */
extern uint32_t SSP_FLASHZONE_GetSize(eSSP_FLASHZONE_PARTITION_ENUM partition);

/**
 * @brief   Get the configured erase unit size of a FlashZone partition.
 * @param   partition FlashZone partition enum.
 * @return  Unit size in bytes, or 0 on invalid partition.
 */
extern uint32_t SSP_FLASHZONE_GetUnitSize(eSSP_FLASHZONE_PARTITION_ENUM partition);

/**
 * @brief   Append the data object registered by a LoopLite partition.
 * @param   partition FlashZone partition enum. The selected partition must use eSSP_FLASHZONE_USAGE_LOOP.
 * @return  RT_EOK on success, otherwise RT_ERROR.
 */
extern rt_err_t SSP_FLASHZONE_LoopWrite(eSSP_FLASHZONE_PARTITION_ENUM partition);

/**
 * @brief   Append the registered data object twice to keep a recent backup record.
 * @param   partition FlashZone partition enum. The selected partition must use eSSP_FLASHZONE_USAGE_LOOP.
 * @return  RT_EOK on success, otherwise RT_ERROR.
 * @note    This is intended for permanent key data such as serial numbers or calibration data.
 */
extern rt_err_t SSP_FLASHZONE_LoopReliableWrite(eSSP_FLASHZONE_PARTITION_ENUM partition);

/**
 * @brief   Read a CRC-valid LoopLite record by reverse index into its registered data object.
 * @param   partition FlashZone partition enum. The selected partition must use eSSP_FLASHZONE_USAGE_LOOP.
 * @param   index Reverse index in the current sequence window, 0 means latest, 1 means second latest.
 * @return  Actual payload length in bytes, or 0 when all records are invalid/not found.
 * @note    If index is larger than the sequence-window count, the earliest sequence-window record is used as the
 *          fallback target.
 */
extern uint32_t SSP_FLASHZONE_LoopRead(eSSP_FLASHZONE_PARTITION_ENUM partition, uint32_t index);

/**
 * @brief   Count records in one LoopLite partition sequence window.
 * @param   partition FlashZone partition enum. The selected partition must use eSSP_FLASHZONE_USAGE_LOOP.
 * @return  Logical record count, or 0 when the partition is invalid or empty.
 * @note    This function returns the RAM cached count maintained after SSP_FLASHZONE_Init().
 * @note    CRC is checked by SSP_FLASHZONE_LoopRead(). Dirty records inside the current window are skipped by
 *          bounded read fallback when possible.
 */
extern uint32_t SSP_FLASHZONE_LoopCount(eSSP_FLASHZONE_PARTITION_ENUM partition);

#endif

#endif
