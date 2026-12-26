/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            LoopLite.c
 * @brief           Compact fixed-length flash ring-history helper.
 * @details         Provides a small flash-media-independent circular history algorithm. The caller supplies direct
 *                  read, write, erase and CRC16 callbacks.
 * @attention       Erase and write callbacks must not be called from ISR context.
 * @author          Codex
 * @version         V1.00
 * @date            2026-05-29
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#include "LoopLite.h"

#define LOOPLITE_ALIGN4(size)              (((size) + 3U) & ~3U)
#define LOOPLITE_INVALID_SLOT              0xFFFFFFFFUL
#define LOOPLITE_META_BYTES                (sizeof(uint32_t) + sizeof(uint16_t))
#define LOOPLITE_RECORD_BYTES_MAX          LOOPLITE_ALIGN4(LOOPLITE_PAYLOAD_MAX + LOOPLITE_META_BYTES)
#define LOOPLITE_RECORD_WORDS_MAX          (LOOPLITE_RECORD_BYTES_MAX / sizeof(uint32_t))
#define LOOPLITE_SEQ_LAST                  (LOOPLITE_SEQ_EMPTY - 1U)

typedef enum
{
    eLOOPLITE_SLOT_EMPTY = 0,
    eLOOPLITE_SLOT_VALID,
    eLOOPLITE_SLOT_DIRTY,
    eLOOPLITE_SLOT_IO_ERROR,
} eLOOPLITE_SLOT_STATUS;

/**
 * @brief   Copy bytes without assuming source or destination alignment.
 * @param   dst Destination buffer.
 * @param   src Source buffer.
 * @param   len Byte length.
 */
static void LoopLite_CopyBytes(void *dst, const void *src, uint32_t len)
{
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    uint32_t i;

    for (i = 0U; i < len; i++)
    {
        d[i] = s[i];
    }
}

/**
 * @brief   Fill bytes without requiring a C library memset implementation.
 * @param   dst Destination buffer.
 * @param   value Fill value.
 * @param   len Byte length.
 */
static void LoopLite_SetBytes(void *dst, uint8_t value, uint32_t len)
{
    uint8_t *d = (uint8_t *)dst;
    uint32_t i;

    for (i = 0U; i < len; i++)
    {
        d[i] = value;
    }
}

/**
 * @brief   Check whether all bytes in a buffer are 0xFF.
 * @param   data Buffer pointer.
 * @param   len Byte length.
 * @return  1 when all bytes are 0xFF, otherwise 0.
 */
static uint8_t LoopLite_IsAllFF(const uint8_t *data, uint32_t len)
{
    uint32_t i;

    for (i = 0U; i < len; i++)
    {
        if (data[i] != 0xFFU)
        {
            return 0U;
        }
    }

    return 1U;
}

/**
 * @brief   Check whether a sequence value is the erased empty value.
 * @param   seq Sequence value.
 * @return  1 when seq is empty, otherwise 0.
 */
static uint8_t LoopLite_SeqIsEmpty(uint32_t seq)
{
    return (seq == LOOPLITE_SEQ_EMPTY) ? 1U : 0U;
}

/**
 * @brief   Move one step forward in the valid sequence ring.
 * @param   seq Current valid sequence value.
 * @return  Next sequence value, wrapping 0xFFFFFFFE back to 0.
 */
static uint32_t LoopLite_SeqNext(uint32_t seq)
{
    return (seq >= LOOPLITE_SEQ_LAST) ? 0U : (seq + 1U);
}

/**
 * @brief   Add a small step in the valid sequence ring.
 * @param   seq Current valid sequence value.
 * @param   step Forward step count.
 * @return  Sequence after step records.
 */
static uint32_t LoopLite_SeqAdd(uint32_t seq, uint32_t step)
{
    uint32_t remain;

    if (LoopLite_SeqIsEmpty(seq) != 0U)
    {
        return LOOPLITE_SEQ_EMPTY;
    }

    while (step > (LOOPLITE_SEQ_LAST - seq))
    {
        remain = (LOOPLITE_SEQ_LAST - seq) + 1U;
        step -= remain;
        seq = 0U;
    }

    return seq + step;
}

/**
 * @brief   Subtract a small step in the valid sequence ring.
 * @param   seq Current valid sequence value.
 * @param   step Backward step count.
 * @return  Sequence before step records.
 */
static uint32_t LoopLite_SeqSub(uint32_t seq, uint32_t step)
{
    uint32_t remain;

    if (LoopLite_SeqIsEmpty(seq) != 0U)
    {
        return LOOPLITE_SEQ_EMPTY;
    }

    while (step > seq)
    {
        remain = seq + 1U;
        step -= remain;
        seq = LOOPLITE_SEQ_LAST;
    }

    return seq - step;
}

/**
 * @brief   Calculate byte offset of a slot.
 * @param   loop LoopLite handle.
 * @param   slot Slot index.
 * @return  Partition-relative byte offset.
 */
static uint32_t LoopLite_GetSlotOffset(const tLOOPLITE_Handle_t *loop, uint32_t slot)
{
    uint32_t unitIndex = slot / loop->RecordsPerUnit;
    uint32_t slotInUnit = slot % loop->RecordsPerUnit;

    return (unitIndex * loop->UnitSize) + (slotInUnit * loop->RecordSize);
}

/**
 * @brief   Enter the caller-provided serialization region.
 * @param   loop LoopLite handle.
 */
static void LoopLite_Lock(tLOOPLITE_Handle_t *loop)
{
    if ((loop != 0) && (loop->Lock != 0))
    {
        loop->Lock(loop->User);
    }
}

/**
 * @brief   Leave the caller-provided serialization region.
 * @param   loop LoopLite handle.
 */
static void LoopLite_Unlock(tLOOPLITE_Handle_t *loop)
{
    if ((loop != 0) && (loop->Unlock != 0))
    {
        loop->Unlock(loop->User);
    }
}

/**
 * @brief   Validate and calculate fixed geometry.
 * @param   loop LoopLite handle.
 * @return  LOOPLITE_OK on success, otherwise LOOPLITE_ERROR.
 */
static int32_t LoopLite_Setup(tLOOPLITE_Handle_t *loop)
{
    if ((loop == 0) || (loop->Read == 0) || (loop->Write == 0) || (loop->Erase == 0) || (loop->Crc16 == 0) ||
        (loop->UnitSize == 0U) || (loop->UnitCount == 0U) || (loop->PayloadLen == 0U) ||
        (loop->PayloadLen > LOOPLITE_PAYLOAD_MAX))
    {
        return LOOPLITE_ERROR;
    }

    loop->RecordSize = LoopLite_GetRecordSize(loop->PayloadLen);
    if (loop->RecordSize == 0U)
    {
        return LOOPLITE_ERROR;
    }

    loop->RecordsPerUnit = loop->UnitSize / loop->RecordSize;
    if (loop->RecordsPerUnit == 0U)
    {
        return LOOPLITE_ERROR;
    }

    if (loop->UnitCount > (0xFFFFFFFFUL / loop->RecordsPerUnit))
    {
        return LOOPLITE_ERROR;
    }

    loop->TotalSlots = loop->RecordsPerUnit * loop->UnitCount;
    return LOOPLITE_OK;
}

/**
 * @brief   Validate that the runtime state was restored by LoopLite_Init().
 * @param   loop LoopLite handle.
 * @return  LOOPLITE_OK on success, otherwise LOOPLITE_ERROR.
 */
static int32_t LoopLite_CheckReady(tLOOPLITE_Handle_t *loop)
{
    if ((LoopLite_Setup(loop) != LOOPLITE_OK) || (loop->Ready == 0U))
    {
        return LOOPLITE_ERROR;
    }

    return LOOPLITE_OK;
}

/**
 * @brief   Read and classify one slot.
 * @param   loop LoopLite handle.
 * @param   slot Slot index.
 * @param   recordWords Caller-provided record buffer.
 * @param   seq Sequence output.
 * @return  Slot status.
 */
static eLOOPLITE_SLOT_STATUS LoopLite_ReadSlot(tLOOPLITE_Handle_t *loop,
                                               uint32_t slot,
                                               uint32_t *recordWords,
                                               uint32_t *seq)
{
    uint8_t *record = (uint8_t *)recordWords;
    uint16_t storedCrc;
    uint16_t calcCrc;

    if ((loop == 0) || (recordWords == 0) || (seq == 0) || (slot >= loop->TotalSlots))
    {
        return eLOOPLITE_SLOT_IO_ERROR;
    }

    *seq = LOOPLITE_SEQ_EMPTY;
    LoopLite_SetBytes(record, 0xFFU, loop->RecordSize);

    if (loop->Read(loop->User, LoopLite_GetSlotOffset(loop, slot), record, loop->RecordSize) != LOOPLITE_OK)
    {
        return eLOOPLITE_SLOT_IO_ERROR;
    }

    LoopLite_CopyBytes(seq, record, sizeof(uint32_t));
    if (LoopLite_SeqIsEmpty(*seq) != 0U)
    {
        if (LoopLite_IsAllFF(record, loop->RecordSize) != 0U)
        {
            return eLOOPLITE_SLOT_EMPTY;
        }

        return eLOOPLITE_SLOT_DIRTY;
    }

    LoopLite_CopyBytes(&storedCrc, &record[sizeof(uint32_t) + loop->PayloadLen], sizeof(uint16_t));
    calcCrc = loop->Crc16(0U, record, sizeof(uint32_t) + loop->PayloadLen);

    if (storedCrc == calcCrc)
    {
        return eLOOPLITE_SLOT_VALID;
    }

    return eLOOPLITE_SLOT_DIRTY;
}

/**
 * @brief   Read only the sequence field of one slot.
 * @param   loop LoopLite handle.
 * @param   slot Slot index.
 * @param   seq Sequence output.
 * @return  LOOPLITE_OK on success, otherwise LOOPLITE_ERROR.
 */
static int32_t LoopLite_ReadSeq(tLOOPLITE_Handle_t *loop, uint32_t slot, uint32_t *seq)
{
    if ((loop == 0) || (seq == 0) || (slot >= loop->TotalSlots))
    {
        return LOOPLITE_ERROR;
    }

    *seq = LOOPLITE_SEQ_EMPTY;
    if (loop->Read(loop->User, LoopLite_GetSlotOffset(loop, slot), (uint8_t *)seq, sizeof(uint32_t)) != LOOPLITE_OK)
    {
        return LOOPLITE_ERROR;
    }

    return LOOPLITE_OK;
}

/**
 * @brief   Calculate the physical slot at a reverse index from the latest valid slot.
 * @param   loop LoopLite handle.
 * @param   index Reverse physical index.
 * @return  Slot index.
 */
static uint32_t LoopLite_GetReverseSlot(const tLOOPLITE_Handle_t *loop, uint32_t index)
{
    if ((loop == 0) || (loop->TotalSlots == 0U) || (loop->LatestSlot == LOOPLITE_INVALID_SLOT))
    {
        return LOOPLITE_INVALID_SLOT;
    }

    return (loop->LatestSlot + loop->TotalSlots - (index % loop->TotalSlots)) % loop->TotalSlots;
}

/**
 * @brief   Reset cached runtime fields before rebuilding them from media.
 * @param   loop LoopLite handle.
 */
static void LoopLite_ResetRuntime(tLOOPLITE_Handle_t *loop)
{
    loop->Ready = 0U;
    loop->ValidCount = 0U;
    loop->LatestSeq = 0U;
    loop->LatestSlot = LOOPLITE_INVALID_SLOT;
    loop->NextSlot = LOOPLITE_INVALID_SLOT;
}

/**
 * @brief   Rebuild cached ring pointers from the latest sequence and slot.
 * @param   loop LoopLite handle.
 * @param   windowCount Current logical record window count.
 */
static void LoopLite_RebuildWindowFromLatest(tLOOPLITE_Handle_t *loop, uint32_t windowCount)
{
    if ((loop == 0) || (loop->LatestSlot == LOOPLITE_INVALID_SLOT))
    {
        return;
    }

    loop->ValidCount = windowCount;
    loop->NextSlot = (loop->LatestSlot + 1U) % loop->TotalSlots;
}

/**
 * @brief   Update cached physical tail after a write attempt or skipped dirty slot.
 * @param   loop LoopLite handle.
 * @param   slot Physical slot that has become the current tail.
 */
static void LoopLite_UpdatePhysicalTail(tLOOPLITE_Handle_t *loop, uint32_t slot)
{
    if ((loop == 0) || (slot >= loop->TotalSlots))
    {
        return;
    }

    loop->NextSlot = (slot + 1U) % loop->TotalSlots;
}

/**
 * @brief   Read the first sequence value in a unit.
 * @param   loop LoopLite handle.
 * @param   unit Unit index.
 * @param   seq Sequence output.
 * @return  LOOPLITE_OK on success, otherwise LOOPLITE_ERROR.
 */
static int32_t LoopLite_ReadUnitHeadSeq(tLOOPLITE_Handle_t *loop, uint32_t unit, uint32_t *seq)
{
    if ((loop == 0) || (seq == 0) || (unit >= loop->UnitCount))
    {
        return LOOPLITE_ERROR;
    }

    return LoopLite_ReadSeq(loop, unit * loop->RecordsPerUnit, seq);
}

/**
 * @brief   Scan one active unit candidate until the first non-continuous slot.
 * @param   loop LoopLite handle.
 * @param   unit Unit index.
 * @param   latestSlot Latest physical slot output.
 * @param   latestSeq Latest sequence output.
 * @param   activeCount Count of contiguous slots in this unit.
 * @return  LOOPLITE_OK on success, otherwise LOOPLITE_ERROR.
 */
static int32_t LoopLite_ScanActiveUnit(tLOOPLITE_Handle_t *loop,
                                       uint32_t unit,
                                       uint32_t *latestSlot,
                                       uint32_t *latestSeq,
                                       uint32_t *activeCount)
{
    uint32_t expectedSeq = LOOPLITE_SEQ_EMPTY;
    uint32_t seq;
    uint32_t slot;
    uint32_t slotInUnit;
    uint8_t found = 0U;

    if ((loop == 0) || (latestSlot == 0) || (latestSeq == 0) || (activeCount == 0) || (unit >= loop->UnitCount))
    {
        return LOOPLITE_ERROR;
    }

    *latestSlot = LOOPLITE_INVALID_SLOT;
    *latestSeq = 0U;
    *activeCount = 0U;

    for (slotInUnit = 0U; slotInUnit < loop->RecordsPerUnit; slotInUnit++)
    {
        slot = (unit * loop->RecordsPerUnit) + slotInUnit;
        if (LoopLite_ReadSeq(loop, slot, &seq) != LOOPLITE_OK)
        {
            return LOOPLITE_ERROR;
        }

        if (LoopLite_SeqIsEmpty(seq) != 0U)
        {
            break;
        }

        if ((found != 0U) && (seq != expectedSeq))
        {
            break;
        }

        found = 1U;
        *latestSlot = slot;
        *latestSeq = seq;
        *activeCount = slotInUnit + 1U;
        expectedSeq = LoopLite_SeqNext(seq);
    }

    return (found != 0U) ? LOOPLITE_OK : LOOPLITE_ERROR;
}

/**
 * @brief   Count physically previous units that continue into an active unit.
 * @param   loop LoopLite handle.
 * @param   activeUnit Active unit candidate.
 * @param   activeHeadSeq Sequence value of active unit slot 0.
 * @param   chainUnitCount Output contiguous unit count.
 * @return  LOOPLITE_OK on success, otherwise LOOPLITE_ERROR.
 */
static int32_t LoopLite_CountBackUnits(tLOOPLITE_Handle_t *loop,
                                       uint32_t activeUnit,
                                       uint32_t activeHeadSeq,
                                       uint32_t *chainUnitCount)
{
    uint32_t curUnit = activeUnit;
    uint32_t curHeadSeq = activeHeadSeq;
    uint32_t prevUnit;
    uint32_t prevHeadSeq;
    uint32_t count = 1U;

    if ((loop == 0) || (chainUnitCount == 0) || (activeUnit >= loop->UnitCount))
    {
        return LOOPLITE_ERROR;
    }

    while (count < loop->UnitCount)
    {
        prevUnit = (curUnit + loop->UnitCount - 1U) % loop->UnitCount;
        if (LoopLite_ReadUnitHeadSeq(loop, prevUnit, &prevHeadSeq) != LOOPLITE_OK)
        {
            return LOOPLITE_ERROR;
        }

        if ((LoopLite_SeqIsEmpty(prevHeadSeq) != 0U) ||
            (curHeadSeq != LoopLite_SeqAdd(prevHeadSeq, loop->RecordsPerUnit)))
        {
            break;
        }

        curUnit = prevUnit;
        curHeadSeq = prevHeadSeq;
        count++;
    }

    *chainUnitCount = count;
    return LOOPLITE_OK;
}

/**
 * @brief   Check whether a candidate window has a CRC-valid record near the tail.
 * @param   loop LoopLite handle.
 * @param   latestSlot Candidate physical tail slot.
 * @param   latestSeq Candidate physical tail sequence.
 * @param   windowCount Candidate logical window count.
 * @return  1 when a nearby CRC-valid record exists, otherwise 0.
 */
static uint8_t LoopLite_CandidateHasValidRecord(tLOOPLITE_Handle_t *loop,
                                                uint32_t latestSlot,
                                                uint32_t latestSeq,
                                                uint32_t windowCount)
{
    uint32_t recordWords[LOOPLITE_RECORD_WORDS_MAX];
    uint32_t seq;
    uint32_t expectedSeq;
    uint32_t slot;
    uint32_t probe;
    uint32_t maxProbe;
    eLOOPLITE_SLOT_STATUS status;

    if ((loop == 0) || (latestSlot == LOOPLITE_INVALID_SLOT) || (windowCount == 0U))
    {
        return 0U;
    }

    maxProbe = windowCount - 1U;
    if (maxProbe > LOOPLITE_ERROR_FALLBACK_MAX)
    {
        maxProbe = LOOPLITE_ERROR_FALLBACK_MAX;
    }

    for (probe = 0U; probe <= maxProbe; probe++)
    {
        slot = (latestSlot + loop->TotalSlots - (probe % loop->TotalSlots)) % loop->TotalSlots;
        expectedSeq = LoopLite_SeqSub(latestSeq, probe);
        status = LoopLite_ReadSlot(loop, slot, recordWords, &seq);
        if (status == eLOOPLITE_SLOT_IO_ERROR)
        {
            return 0U;
        }

        if ((status == eLOOPLITE_SLOT_VALID) && (seq == expectedSeq))
        {
            return 1U;
        }
    }

    return 0U;
}

/**
 * @brief   Evaluate one active unit candidate and update the best runtime candidate.
 * @param   loop LoopLite handle.
 * @param   unit Active unit candidate.
 * @param   bestFound Whether a candidate has already been selected.
 * @param   bestWindowCount Best logical window count.
 * @param   bestLatestSlot Best latest slot.
 * @param   bestLatestSeq Best latest seq.
 * @return  LOOPLITE_OK on success, otherwise LOOPLITE_ERROR.
 */
static int32_t LoopLite_EvaluateCandidate(tLOOPLITE_Handle_t *loop,
                                          uint32_t unit,
                                          uint8_t *bestFound,
                                          uint32_t *bestWindowCount,
                                          uint32_t *bestLatestSlot,
                                          uint32_t *bestLatestSeq)
{
    uint32_t activeHeadSeq;
    uint32_t activeCount;
    uint32_t chainUnitCount;
    uint32_t latestSlot;
    uint32_t latestSeq;
    uint32_t windowCount;

    if ((loop == 0) || (bestFound == 0) || (bestWindowCount == 0) || (bestLatestSlot == 0) ||
        (bestLatestSeq == 0))
    {
        return LOOPLITE_ERROR;
    }

    if (LoopLite_ReadUnitHeadSeq(loop, unit, &activeHeadSeq) != LOOPLITE_OK)
    {
        return LOOPLITE_ERROR;
    }

    if (LoopLite_ScanActiveUnit(loop, unit, &latestSlot, &latestSeq, &activeCount) != LOOPLITE_OK)
    {
        return LOOPLITE_OK;
    }

    if (LoopLite_CountBackUnits(loop, unit, activeHeadSeq, &chainUnitCount) != LOOPLITE_OK)
    {
        return LOOPLITE_ERROR;
    }

    windowCount = ((chainUnitCount - 1U) * loop->RecordsPerUnit) + activeCount;
    if (windowCount > loop->TotalSlots)
    {
        windowCount = loop->TotalSlots;
    }

    if (LoopLite_CandidateHasValidRecord(loop, latestSlot, latestSeq, windowCount) == 0U)
    {
        return LOOPLITE_OK;
    }

    if ((*bestFound == 0U) || (windowCount > *bestWindowCount))
    {
        *bestFound = 1U;
        *bestWindowCount = windowCount;
        *bestLatestSlot = latestSlot;
        *bestLatestSeq = latestSeq;
    }

    return LOOPLITE_OK;
}

/**
 * @brief   Rebuild runtime state by scanning unit heads and the active unit.
 * @param   loop LoopLite handle.
 * @return  LOOPLITE_OK on success, otherwise LOOPLITE_ERROR.
 */
static int32_t LoopLite_Scan(tLOOPLITE_Handle_t *loop)
{
    uint32_t curHeadSeq;
    uint32_t nextHeadSeq;
    uint32_t nextUnit;
    uint32_t unit;
    uint32_t bestWindowCount = 0U;
    uint32_t bestLatestSlot = LOOPLITE_INVALID_SLOT;
    uint32_t bestLatestSeq = 0U;
    uint8_t bestFound = 0U;

    if (LoopLite_Setup(loop) != LOOPLITE_OK)
    {
        return LOOPLITE_ERROR;
    }

    LoopLite_ResetRuntime(loop);

    for (unit = 0U; unit < loop->UnitCount; unit++)
    {
        if (LoopLite_ReadUnitHeadSeq(loop, unit, &curHeadSeq) != LOOPLITE_OK)
        {
            return LOOPLITE_ERROR;
        }

        if (LoopLite_SeqIsEmpty(curHeadSeq) != 0U)
        {
            continue;
        }

        nextUnit = (unit + 1U) % loop->UnitCount;
        if (LoopLite_ReadUnitHeadSeq(loop, nextUnit, &nextHeadSeq) != LOOPLITE_OK)
        {
            return LOOPLITE_ERROR;
        }

        if ((LoopLite_SeqIsEmpty(nextHeadSeq) != 0U) ||
            (nextHeadSeq != LoopLite_SeqAdd(curHeadSeq, loop->RecordsPerUnit)))
        {
            if (LoopLite_EvaluateCandidate(loop,
                                           unit,
                                           &bestFound,
                                           &bestWindowCount,
                                           &bestLatestSlot,
                                           &bestLatestSeq) != LOOPLITE_OK)
            {
                return LOOPLITE_ERROR;
            }
        }
    }

    if (bestFound == 0U)
    {
        loop->NextSlot = 0U;
        loop->Ready = 1U;
        return LOOPLITE_OK;
    }

    loop->LatestSeq = bestLatestSeq;
    loop->LatestSlot = bestLatestSlot;
    LoopLite_RebuildWindowFromLatest(loop, bestWindowCount);
    loop->Ready = 1U;
    return LOOPLITE_OK;
}

/**
 * @brief   Erase one unit and update cached sequence-window state.
 * @param   loop LoopLite handle.
 * @param   unitIndex Unit index to erase.
 * @return  LOOPLITE_OK on success, otherwise LOOPLITE_ERROR.
 */
static int32_t LoopLite_EraseUnit(tLOOPLITE_Handle_t *loop, uint32_t unitIndex)
{
    uint32_t erasedCount;

    if ((loop == 0) || (unitIndex >= loop->UnitCount))
    {
        return LOOPLITE_ERROR;
    }

    if (loop->Erase(loop->User, unitIndex * loop->UnitSize, loop->UnitSize) != LOOPLITE_OK)
    {
        return LOOPLITE_ERROR;
    }

    erasedCount = loop->RecordsPerUnit;
    if (erasedCount > loop->ValidCount)
    {
        erasedCount = loop->ValidCount;
    }

    if (erasedCount >= loop->ValidCount)
    {
        loop->ValidCount = 0U;
        loop->LatestSeq = 0U;
        loop->LatestSlot = LOOPLITE_INVALID_SLOT;
    }
    else
    {
        loop->ValidCount -= erasedCount;
    }

    return LOOPLITE_OK;
}

/**
 * @brief   Prepare one record buffer.
 * @param   loop LoopLite handle.
 * @param   seq Sequence value.
 * @param   payload Fixed-length payload pointer.
 * @param   recordWords Caller-provided record buffer.
 */
static void LoopLite_PrepareRecord(tLOOPLITE_Handle_t *loop, uint32_t seq, const void *payload, uint32_t *recordWords)
{
    uint8_t *record = (uint8_t *)recordWords;
    uint16_t crc;

    LoopLite_SetBytes(record, 0xFFU, loop->RecordSize);
    LoopLite_CopyBytes(record, &seq, sizeof(uint32_t));
    LoopLite_CopyBytes(&record[sizeof(uint32_t)], payload, loop->PayloadLen);
    crc = loop->Crc16(0U, record, sizeof(uint32_t) + loop->PayloadLen);
    LoopLite_CopyBytes(&record[sizeof(uint32_t) + loop->PayloadLen], &crc, sizeof(uint16_t));
}

uint32_t LoopLite_GetRecordSize(uint32_t payloadLen)
{
    if ((payloadLen == 0U) || (payloadLen > LOOPLITE_PAYLOAD_MAX))
    {
        return 0U;
    }

    return LOOPLITE_ALIGN4(sizeof(uint32_t) + payloadLen + sizeof(uint16_t));
}

int32_t LoopLite_Init(tLOOPLITE_Handle_t *loop)
{
    int32_t result;

    LoopLite_Lock(loop);
    result = LoopLite_Scan(loop);
    LoopLite_Unlock(loop);

    return result;
}

int32_t LoopLite_Format(tLOOPLITE_Handle_t *loop)
{
    uint32_t unit;
    int32_t result = LOOPLITE_ERROR;

    LoopLite_Lock(loop);

    if (LoopLite_Setup(loop) != LOOPLITE_OK)
    {
        goto exit;
    }

    loop->Ready = 0U;
    for (unit = 0U; unit < loop->UnitCount; unit++)
    {
        if (loop->Erase(loop->User, unit * loop->UnitSize, loop->UnitSize) != LOOPLITE_OK)
        {
            goto exit;
        }
    }

    result = LoopLite_Scan(loop);

exit:
    LoopLite_Unlock(loop);
    return result;
}

int32_t LoopLite_Write(tLOOPLITE_Handle_t *loop, const void *payload)
{
    uint32_t recordWords[LOOPLITE_RECORD_WORDS_MAX];
    uint32_t writeSlot;
    uint32_t writeSeq;
    uint32_t checkSeq;
    uint32_t writeUnit;
    eLOOPLITE_SLOT_STATUS status;
    int32_t result = LOOPLITE_ERROR;

    LoopLite_Lock(loop);

    if ((payload == 0) || (LoopLite_CheckReady(loop) != LOOPLITE_OK))
    {
        goto exit;
    }

    writeSeq = (loop->LatestSlot == LOOPLITE_INVALID_SLOT) ? 0U : LoopLite_SeqNext(loop->LatestSeq);
    writeSlot = loop->NextSlot;
    if (writeSlot >= loop->TotalSlots)
    {
        writeSlot = 0U;
    }
    writeUnit = writeSlot / loop->RecordsPerUnit;

    status = LoopLite_ReadSlot(loop, writeSlot, recordWords, &checkSeq);
    if (status == eLOOPLITE_SLOT_IO_ERROR)
    {
        goto exit;
    }

    if ((status != eLOOPLITE_SLOT_EMPTY) && ((writeSlot % loop->RecordsPerUnit) == 0U))
    {
        if (LoopLite_EraseUnit(loop, writeUnit) != LOOPLITE_OK)
        {
            goto exit;
        }
    }

    LoopLite_PrepareRecord(loop, writeSeq, payload, recordWords);

    if (loop->Write(loop->User, LoopLite_GetSlotOffset(loop, writeSlot), (const uint8_t *)recordWords,
                    loop->RecordSize) != LOOPLITE_OK)
    {
        LoopLite_UpdatePhysicalTail(loop, writeSlot);
        goto exit;
    }

    if ((LoopLite_ReadSlot(loop, writeSlot, recordWords, &checkSeq) != eLOOPLITE_SLOT_VALID) ||
        (checkSeq != writeSeq))
    {
        LoopLite_UpdatePhysicalTail(loop, writeSlot);
        goto exit;
    }

    if (loop->ValidCount == 0U)
    {
        loop->ValidCount = 1U;
    }
    else if (loop->ValidCount < loop->TotalSlots)
    {
        loop->ValidCount++;
    }
    else
    {
        loop->ValidCount = loop->TotalSlots;
    }

    loop->LatestSeq = writeSeq;
    loop->LatestSlot = writeSlot;
    LoopLite_UpdatePhysicalTail(loop, writeSlot);
    result = LOOPLITE_OK;

exit:
    LoopLite_Unlock(loop);
    return result;
}

uint32_t LoopLite_Read(tLOOPLITE_Handle_t *loop, uint32_t index, void *payload)
{
    uint32_t recordWords[LOOPLITE_RECORD_WORDS_MAX];
    uint32_t seq;
    uint32_t expectedSeq;
    uint32_t directSlot;
    uint32_t probe;
    uint32_t physicalIndex;
    eLOOPLITE_SLOT_STATUS status;
    uint8_t *record = (uint8_t *)recordWords;
    uint32_t result = 0U;

    LoopLite_Lock(loop);

    if ((payload == 0) || (LoopLite_CheckReady(loop) != LOOPLITE_OK) || (loop->ValidCount == 0U) ||
        (loop->LatestSlot == LOOPLITE_INVALID_SLOT))
    {
        goto exit;
    }

    if (index >= loop->ValidCount)
    {
        index = loop->ValidCount - 1U;
    }

    physicalIndex = index;
    for (probe = 0U; probe <= LOOPLITE_ERROR_FALLBACK_MAX; probe++)
    {
        directSlot = LoopLite_GetReverseSlot(loop, physicalIndex);
        if (directSlot == LOOPLITE_INVALID_SLOT)
        {
            break;
        }

        expectedSeq = LoopLite_SeqSub(loop->LatestSeq, physicalIndex);
        status = LoopLite_ReadSlot(loop, directSlot, recordWords, &seq);
        if (status == eLOOPLITE_SLOT_IO_ERROR)
        {
            break;
        }

        if ((status == eLOOPLITE_SLOT_VALID) && (seq == expectedSeq))
        {
            LoopLite_CopyBytes(payload, &record[sizeof(uint32_t)], loop->PayloadLen);
            result = loop->PayloadLen;
            break;
        }

        physicalIndex++;
        if (physicalIndex >= loop->ValidCount)
        {
            break;
        }
    }

exit:
    LoopLite_Unlock(loop);
    return result;
}

uint32_t LoopLite_Count(tLOOPLITE_Handle_t *loop)
{
    uint32_t count = 0U;

    LoopLite_Lock(loop);
    if (LoopLite_CheckReady(loop) == LOOPLITE_OK)
    {
        count = loop->ValidCount;
    }
    LoopLite_Unlock(loop);

    return count;
}
