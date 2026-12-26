/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            LoopLite.h
 * @brief           Compact fixed-length flash ring-history helper.
 * @details         LoopLite stores records as seq(4B) + fixed payload + crc16(2B) + 4-byte padding. Seq uses
 *                  0x00000000..0xFFFFFFFE and wraps back to 0; 0xFFFFFFFF is reserved as the erased empty value.
 *                  The caller owns physical read, write and erase callbacks.
 * @attention       The destination flash area must use erase value 0xFF.
 * @author          Codex
 * @version         V1.00
 * @date            2026-05-29
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#ifndef __LOOPLITE_H__
#define __LOOPLITE_H__

#include <stdint.h>

#ifndef LOOPLITE_PAYLOAD_MAX
#define LOOPLITE_PAYLOAD_MAX           32U
#endif

#ifndef LOOPLITE_ERROR_FALLBACK_MAX
#define LOOPLITE_ERROR_FALLBACK_MAX    4U
#endif

#define LOOPLITE_OK                    0
#define LOOPLITE_ERROR                 (-1)
#define LOOPLITE_SEQ_EMPTY             0xFFFFFFFFUL

typedef uint16_t (*tLOOPLITE_CRC16Func)(uint16_t init, uint8_t *data, uint32_t len);
typedef int32_t (*tLOOPLITE_ReadFunc)(void *user, uint32_t offset, uint8_t *data, uint32_t len);
typedef int32_t (*tLOOPLITE_WriteFunc)(void *user, uint32_t offset, const uint8_t *data, uint32_t len);
typedef int32_t (*tLOOPLITE_EraseFunc)(void *user, uint32_t offset, uint32_t len);
typedef void (*tLOOPLITE_LockFunc)(void *user);

/**
 * @struct  tLOOPLITE_Handle_t
 * @brief   LoopLite runtime handle.
 * @note    Fill UnitSize, UnitCount, PayloadLen, User and callbacks before calling LoopLite_Init().
 * @note    Lock and Unlock are optional. Use a task-level mutex when multiple contexts may access the same handle.
 *          Do not use a long global interrupt-disabled critical section around Flash erase/write operations.
 */
typedef struct
{
    uint32_t UnitSize;
    uint32_t UnitCount;
    uint32_t PayloadLen;
    void *User;
    tLOOPLITE_ReadFunc Read;
    tLOOPLITE_WriteFunc Write;
    tLOOPLITE_EraseFunc Erase;
    tLOOPLITE_CRC16Func Crc16;
    tLOOPLITE_LockFunc Lock;
    tLOOPLITE_LockFunc Unlock;
    uint32_t RecordSize;
    uint32_t RecordsPerUnit;
    uint32_t TotalSlots;
    uint32_t ValidCount;
    uint32_t LatestSeq;
    uint32_t LatestSlot;
    uint32_t NextSlot;
    uint8_t Ready;
} tLOOPLITE_Handle_t;

/**
 * @brief   Calculate one LoopLite record size.
 * @param   payloadLen Fixed payload byte length.
 * @return  4-byte aligned record size, or 0 when payloadLen is invalid.
 */
extern uint32_t LoopLite_GetRecordSize(uint32_t payloadLen);

/**
 * @brief   Initialize and scan a LoopLite partition.
 * @param   loop LoopLite handle.
 * @return  LOOPLITE_OK on success, otherwise LOOPLITE_ERROR.
 * @note    This API performs a staged sequence scan: unit heads are checked by physical +1 continuity, then the
 *          active unit is scanned by slot-level +1 continuity.
 */
extern int32_t LoopLite_Init(tLOOPLITE_Handle_t *loop);

/**
 * @brief   Erase all units in a LoopLite partition and rebuild an empty runtime state.
 * @param   loop LoopLite handle.
 * @return  LOOPLITE_OK on success, otherwise LOOPLITE_ERROR.
 * @warning This API destroys all stored records in the partition.
 */
extern int32_t LoopLite_Format(tLOOPLITE_Handle_t *loop);

/**
 * @brief   Append one fixed-length payload record.
 * @param   loop LoopLite handle.
 * @param   payload Payload pointer. Length is loop->PayloadLen.
 * @return  LOOPLITE_OK on success, otherwise LOOPLITE_ERROR.
 * @note    LoopLite_Init() must complete before calling this API.
 */
extern int32_t LoopLite_Write(tLOOPLITE_Handle_t *loop, const void *payload);

/**
 * @brief   Read one CRC-valid record by reverse index.
 * @param   loop LoopLite handle.
 * @param   index Reverse index in the current sequence window, 0 means latest.
 * @param   payload Destination payload pointer. Length is loop->PayloadLen.
 * @return  Payload length on success, otherwise 0.
 * @note    If index is too large, the earliest sequence-window record is used as the fallback target.
 * @note    LoopLite_Init() must complete before calling this API.
 */
extern uint32_t LoopLite_Read(tLOOPLITE_Handle_t *loop, uint32_t index, void *payload);

/**
 * @brief   Count records in the current LoopLite sequence window.
 * @param   loop LoopLite handle.
 * @return  Logical record count, or 0 on invalid/empty partition.
 * @note    Returns the RAM cached count maintained after LoopLite_Init().
 * @note    CRC is checked when records are read. Dirty records inside the current window may make a specific
 *          LoopLite_Read() request fall back or fail.
 */
extern uint32_t LoopLite_Count(tLOOPLITE_Handle_t *loop);

#endif
