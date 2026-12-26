/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            SSP_FLASHZONE.c
 * @brief           Unified FlashZone partition implementation.
 * @details         Dispatches partition operations to MCU Flash or external NOR Flash drivers and wraps LoopLite for
 *                  registered fixed-length history data objects.
 * @attention       Erase and write operations must only be called from task or main-loop context.
 * @author          Codex
 * @version         V2.10
 * @date            2026-05-29
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#include "SSP_FLASHZONE.h"

#ifdef SSP_USED_MODULE_FLASHZONE

#include "ProjectConfig.h"
#include "LoopLite.h"
#include "MSP_CRC.h"

#define DBG_LEVEL DBG_LOG
#define DBG_SECTION_NAME  "FLASHZONE"
#include <rtdbg.h>

#define SSP_FLASHZONE_IO_RETRY_MAX     3U

static tLOOPLITE_Handle_t gsSSPFlashZoneLoop[eSSP_FLASHZONE_PARTITION_MAX];
static uint32_t gsSSPFlashZoneLoopPartId[eSSP_FLASHZONE_PARTITION_MAX];
static tSSP_FLASHZONE_CRC16Func gsSSPFlashZoneCRC16Func = MSP_CRC_16_XMODEM;
static tSSP_FLASHZONE_LockFunc gsSSPFlashZoneLock[eSSP_FLASHZONE_PARTITION_MAX];
static tSSP_FLASHZONE_LockFunc gsSSPFlashZoneUnlock[eSSP_FLASHZONE_PARTITION_MAX];
static uint8_t gsSSPFlashZoneMediumOk[eSSP_FLASHZONE_MEDIUM_MAX];
static uint8_t gsSSPFlashZoneLoopPartOk[eSSP_FLASHZONE_PARTITION_MAX];
static uint8_t gsSSPFlashZonePartitionOk = 0U;
static uint8_t gsSSPFlashZoneLoopOk = 0U;

static rt_err_t SSP_FLASHZONE_InitPartitions(void);
static rt_err_t SSP_FLASHZONE_InitLoopPartition(eSSP_FLASHZONE_PARTITION_ENUM partition);
static int32_t SSP_FLASHZONE_LoopReadPort(void *user, uint32_t offset, uint8_t *data, uint32_t len);
static int32_t SSP_FLASHZONE_LoopWritePort(void *user, uint32_t offset, const uint8_t *data, uint32_t len);
static int32_t SSP_FLASHZONE_LoopErasePort(void *user, uint32_t offset, uint32_t len);

/**
 * @brief   Get one registered storage medium port.
 * @param   medium FlashZone storage medium.
 * @return  Medium port pointer, or NULL when unsupported.
 */
static const tSSP_FLASHZONE_Medium_t *SSP_FLASHZONE_GetMedium(eSSP_FLASHZONE_MEDIUM_ENUM medium)
{
    if (medium >= eSSP_FLASHZONE_MEDIUM_MAX)
    {
        return NULL;
    }

    return &gSSP_FLASHZONE_MediumList[medium];
}

/**
 * @brief   Validate one registered storage medium.
 * @param   medium FlashZone storage medium.
 * @return  RT_EOK on success, otherwise RT_ERROR.
 */
static rt_err_t SSP_FLASHZONE_CheckMedium(eSSP_FLASHZONE_MEDIUM_ENUM medium)
{
    const tSSP_FLASHZONE_Medium_t *port = SSP_FLASHZONE_GetMedium(medium);

    if ((port == NULL) || (port->TotalSize == 0U) || (port->UnitSize == 0U) || (port->Init == NULL) ||
        (port->Read == NULL) || (port->Write == NULL) || (port->Erase == NULL))
    {
        LOG_E("m%u bad", medium);
        return RT_ERROR;
    }

    return RT_EOK;
}

/**
 * @brief   Initialize one storage medium through its registered standard port.
 * @param   medium FlashZone storage medium.
 * @return  RT_EOK on success, otherwise RT_ERROR.
 */
static rt_err_t SSP_FLASHZONE_InitMedium(eSSP_FLASHZONE_MEDIUM_ENUM medium)
{
    const tSSP_FLASHZONE_Medium_t *port;
    uint32_t retry;

    if (medium >= eSSP_FLASHZONE_MEDIUM_MAX)
    {
        return RT_ERROR;
    }

    if (gsSSPFlashZoneMediumOk[medium] != 0U)
    {
        return RT_EOK;
    }

    if (SSP_FLASHZONE_CheckMedium(medium) != RT_EOK)
    {
        return RT_ERROR;
    }

    port = &gSSP_FLASHZONE_MediumList[medium];
    for (retry = 0U; retry < SSP_FLASHZONE_IO_RETRY_MAX; retry++)
    {
        if (port->Init() == 0)
        {
            gsSSPFlashZoneMediumOk[medium] = 1U;
            return RT_EOK;
        }
    }

    LOG_E("m%u init", medium);
    return RT_ERROR;
}

/**
 * @brief   Return the physical erase unit of one storage medium.
 * @param   medium FlashZone storage medium.
 * @return  Physical erase unit in bytes, or 0 when unsupported.
 */
static uint32_t SSP_FLASHZONE_GetMediumUnit(eSSP_FLASHZONE_MEDIUM_ENUM medium)
{
    const tSSP_FLASHZONE_Medium_t *port = SSP_FLASHZONE_GetMedium(medium);

    return (port != NULL) ? port->UnitSize : 0U;
}

/**
 * @brief   Return the physical byte capacity of one storage medium.
 * @param   medium FlashZone storage medium.
 * @return  Medium size in bytes, or 0 when unsupported.
 */
static uint32_t SSP_FLASHZONE_GetMediumSize(eSSP_FLASHZONE_MEDIUM_ENUM medium)
{
    const tSSP_FLASHZONE_Medium_t *port = SSP_FLASHZONE_GetMedium(medium);

    return (port != NULL) ? port->TotalSize : 0U;
}

/**
 * @brief   Convert a configured start address to a medium-relative offset.
 * @param   cfg Partition configuration.
 * @param   offset Medium-relative offset output.
 * @return  RT_EOK on success, otherwise RT_ERROR.
 */
static rt_err_t SSP_FLASHZONE_GetMediumOffset(const tSSP_FLASHZONE_Partition_t *cfg, uint32_t *offset)
{
    const tSSP_FLASHZONE_Medium_t *port;

    if ((cfg == NULL) || (offset == NULL))
    {
        return RT_ERROR;
    }

    port = SSP_FLASHZONE_GetMedium(cfg->Medium);
    if (port == NULL)
    {
        return RT_ERROR;
    }

    if (cfg->StartAddr < port->BaseAddr)
    {
        return RT_ERROR;
    }

    *offset = cfg->StartAddr - port->BaseAddr;
    return RT_EOK;
}

/**
 * @brief   Calculate partition byte size from configured unit size and unit count.
 * @param   cfg Partition configuration.
 * @return  Partition size in bytes, or 0 on overflow.
 */
static uint32_t SSP_FLASHZONE_GetPartitionSizeRaw(const tSSP_FLASHZONE_Partition_t *cfg)
{
    if ((cfg == NULL) || (cfg->UnitSize == 0U) || (cfg->UnitCount == 0U))
    {
        return 0U;
    }

    if (cfg->UnitCount > (0xFFFFFFFFUL / cfg->UnitSize))
    {
        return 0U;
    }

    return cfg->UnitSize * cfg->UnitCount;
}

/**
 * @brief   Check whether two ranges overlap.
 * @param   aStart First range start.
 * @param   aSize First range size.
 * @param   bStart Second range start.
 * @param   bSize Second range size.
 * @return  1 when ranges overlap, otherwise 0.
 */
static uint8_t SSP_FLASHZONE_IsOverlap(uint32_t aStart, uint32_t aSize, uint32_t bStart, uint32_t bSize)
{
    uint32_t aEnd = aStart + aSize;
    uint32_t bEnd = bStart + bSize;

    if ((aEnd < aStart) || (bEnd < bStart))
    {
        return 1U;
    }

    if ((aStart < bEnd) && (bStart < aEnd))
    {
        return 1U;
    }

    return 0U;
}

/**
 * @brief   Validate one Loop partition object binding.
 * @param   partition FlashZone partition enum.
 * @return  RT_EOK on success, otherwise RT_ERROR.
 */
static rt_err_t SSP_FLASHZONE_CheckLoopPartition(eSSP_FLASHZONE_PARTITION_ENUM partition)
{
    const tSSP_FLASHZONE_Partition_t *cfg;
    uint32_t recordSize;

    if (partition >= eSSP_FLASHZONE_PARTITION_MAX)
    {
        return RT_ERROR;
    }

    cfg = &gSSP_FLASHZONE_PartitionList[partition];
    if (cfg->Usage != eSSP_FLASHZONE_USAGE_LOOP)
    {
        LOG_E("p%u !loop", partition);
        return RT_ERROR;
    }

    if ((cfg->Data == NULL) || (cfg->Len == 0U) || (cfg->Len > SSP_FLASHZONE_PAYLOAD_MAX) ||
        (cfg->Len > LOOPLITE_PAYLOAD_MAX))
    {
        LOG_E("p%u bind%u", partition, cfg->Len);
        return RT_ERROR;
    }

    if (gsSSPFlashZoneCRC16Func == NULL)
    {
        LOG_E("crc null");
        return RT_ERROR;
    }

    recordSize = LoopLite_GetRecordSize(cfg->Len);
    if ((recordSize == 0U) || ((cfg->UnitSize / recordSize) == 0U))
    {
        LOG_E("p%u rec%u", partition, cfg->Len);
        return RT_ERROR;
    }

    return RT_EOK;
}

/**
 * @brief   Check one Loop partition for runtime public API access.
 * @param   partition FlashZone partition enum.
 * @return  RT_EOK on success, otherwise RT_ERROR.
 */
static rt_err_t SSP_FLASHZONE_CheckLoopRuntime(eSSP_FLASHZONE_PARTITION_ENUM partition)
{
    if (partition >= eSSP_FLASHZONE_PARTITION_MAX)
    {
        return RT_ERROR;
    }

    if (SSP_FLASHZONE_Init() != RT_EOK)
    {
        return RT_ERROR;
    }

    if (gSSP_FLASHZONE_PartitionList[partition].Usage != eSSP_FLASHZONE_USAGE_LOOP)
    {
        return RT_ERROR;
    }

    if (gsSSPFlashZoneLoopPartOk[partition] == 0U)
    {
        if (SSP_FLASHZONE_InitLoopPartition(partition) != RT_EOK)
        {
            return RT_ERROR;
        }

        gsSSPFlashZoneLoopPartOk[partition] = 1U;
    }

    return RT_EOK;
}

/**
 * @brief   Validate one Direct partition before public Direct API access.
 * @param   partition FlashZone partition enum.
 * @return  RT_EOK on success, otherwise RT_ERROR.
 */
static rt_err_t SSP_FLASHZONE_CheckDirectPartition(eSSP_FLASHZONE_PARTITION_ENUM partition)
{
    if (partition >= eSSP_FLASHZONE_PARTITION_MAX)
    {
        return RT_ERROR;
    }

    if (SSP_FLASHZONE_InitPartitions() != RT_EOK)
    {
        return RT_ERROR;
    }

    if (gSSP_FLASHZONE_PartitionList[partition].Usage != eSSP_FLASHZONE_USAGE_DIRECT)
    {
        LOG_E("p%u !dir", partition);
        return RT_ERROR;
    }

    return RT_EOK;
}

/**
 * @brief   Validate all FlashZone partition table entries.
 * @return  RT_EOK on success, otherwise RT_ERROR.
 */
static rt_err_t SSP_FLASHZONE_InitPartitions(void)
{
    uint32_t i;
    uint32_t j;
    uint32_t unit;
    uint32_t mediumSize;
    uint32_t mediumOffset;
    uint32_t size;
    uint32_t otherSize;
    const tSSP_FLASHZONE_Partition_t *cfg;
    const tSSP_FLASHZONE_Partition_t *other;

    if (gsSSPFlashZonePartitionOk != 0U)
    {
        return RT_EOK;
    }

    for (i = 0U; i < eSSP_FLASHZONE_PARTITION_MAX; i++)
    {
        cfg = &gSSP_FLASHZONE_PartitionList[i];
        unit = SSP_FLASHZONE_GetMediumUnit(cfg->Medium);
        mediumSize = SSP_FLASHZONE_GetMediumSize(cfg->Medium);
        size = SSP_FLASHZONE_GetPartitionSizeRaw(cfg);

        if ((unit == 0U) || (mediumSize == 0U))
        {
            LOG_E("p%u med%u", i, cfg->Medium);
            return RT_ERROR;
        }

        if (size == 0U)
        {
            LOG_E("p%u size", i);
            return RT_ERROR;
        }

        if (((cfg->StartAddr % unit) != 0U) || (cfg->UnitSize != unit))
        {
            LOG_E("p%u align", i);
            return RT_ERROR;
        }

        if (SSP_FLASHZONE_GetMediumOffset(cfg, &mediumOffset) != RT_EOK)
        {
            LOG_E("p%u addr", i);
            return RT_ERROR;
        }

        if ((mediumOffset > mediumSize) || (size > (mediumSize - mediumOffset)))
        {
            LOG_E("p%u over", i);
            return RT_ERROR;
        }

        if (cfg->Usage == eSSP_FLASHZONE_USAGE_LOOP)
        {
            if (SSP_FLASHZONE_CheckLoopPartition((eSSP_FLASHZONE_PARTITION_ENUM)i) != RT_EOK)
            {
                return RT_ERROR;
            }
        }
        else if (cfg->Usage == eSSP_FLASHZONE_USAGE_DIRECT)
        {
            if ((cfg->Data != NULL) || (cfg->Len != 0U))
            {
                LOG_E("p%u dirbind", i);
                return RT_ERROR;
            }
        }
        else
        {
            LOG_E("p%u use%u", i, cfg->Usage);
            return RT_ERROR;
        }

        for (j = i + 1U; j < eSSP_FLASHZONE_PARTITION_MAX; j++)
        {
            other = &gSSP_FLASHZONE_PartitionList[j];
            otherSize = SSP_FLASHZONE_GetPartitionSizeRaw(other);
            if ((cfg->Medium == other->Medium) &&
                (SSP_FLASHZONE_IsOverlap(cfg->StartAddr, size, other->StartAddr, otherSize) != 0U))
            {
                LOG_E("p%u ovlp%u", i, j);
                return RT_ERROR;
            }
        }
    }

    gsSSPFlashZonePartitionOk = 1U;
    return RT_EOK;
}

/**
 * @brief   Check a partition offset range.
 * @param   partition FlashZone partition enum.
 * @param   offset Offset from partition start.
 * @param   len Byte length.
 * @return  RT_EOK on success, otherwise RT_ERROR.
 */
static rt_err_t SSP_FLASHZONE_CheckRange(eSSP_FLASHZONE_PARTITION_ENUM partition, uint32_t offset, uint32_t len)
{
    uint32_t size;

    if (partition >= eSSP_FLASHZONE_PARTITION_MAX)
    {
        return RT_ERROR;
    }

    if (SSP_FLASHZONE_InitPartitions() != RT_EOK)
    {
        return RT_ERROR;
    }

    size = SSP_FLASHZONE_GetPartitionSizeRaw(&gSSP_FLASHZONE_PartitionList[partition]);
    if ((offset > size) || (len > (size - offset)))
    {
        LOG_E("p%u rng", partition);
        return RT_ERROR;
    }

    return RT_EOK;
}

/**
 * @brief   Convert a partition offset to a physical driver address.
 * @param   partition FlashZone partition enum.
 * @param   offset Partition-relative byte offset.
 * @return  Driver address for the selected medium.
 */
static uint32_t SSP_FLASHZONE_GetPhysicalAddr(eSSP_FLASHZONE_PARTITION_ENUM partition, uint32_t offset)
{
    const tSSP_FLASHZONE_Partition_t *cfg = &gSSP_FLASHZONE_PartitionList[partition];

    return cfg->StartAddr + offset;
}

/**
 * @brief   Configure and scan one LoopLite handle from a FlashZone partition.
 * @param   partition FlashZone partition enum.
 * @return  RT_EOK on success, otherwise RT_ERROR.
 */
static rt_err_t SSP_FLASHZONE_InitLoopPartition(eSSP_FLASHZONE_PARTITION_ENUM partition)
{
    const tSSP_FLASHZONE_Partition_t *cfg;
    tLOOPLITE_Handle_t *loop;

    if (SSP_FLASHZONE_CheckLoopPartition(partition) != RT_EOK)
    {
        return RT_ERROR;
    }

    cfg = &gSSP_FLASHZONE_PartitionList[partition];
    loop = &gsSSPFlashZoneLoop[partition];
    gsSSPFlashZoneLoopPartId[partition] = (uint32_t)partition;

    loop->UnitSize = cfg->UnitSize;
    loop->UnitCount = cfg->UnitCount;
    loop->PayloadLen = cfg->Len;
    loop->User = &gsSSPFlashZoneLoopPartId[partition];
    loop->Read = SSP_FLASHZONE_LoopReadPort;
    loop->Write = SSP_FLASHZONE_LoopWritePort;
    loop->Erase = SSP_FLASHZONE_LoopErasePort;
    loop->Crc16 = gsSSPFlashZoneCRC16Func;
    loop->Lock = gsSSPFlashZoneLock[partition];
    loop->Unlock = gsSSPFlashZoneUnlock[partition];

    if (LoopLite_Init(loop) != LOOPLITE_OK)
    {
        LOG_W("p%u fmt", partition);
        if (LoopLite_Format(loop) != LOOPLITE_OK)
        {
            LOG_E("p%u fmtfail", partition);
            return RT_ERROR;
        }

        LOG_W("p%u fmtok", partition);
    }

    return RT_EOK;
}

/**
 * @brief   Replace the LoopLite CRC16 callback.
 * @param   func Callback with the same signature as MSP_CRC_16_XMODEM.
 * @note    Call before SSP_FLASHZONE_Init whenever stored LoopLite records must use the new CRC function.
 */
void SSP_FLASHZONE_SetCRC16Func(tSSP_FLASHZONE_CRC16Func func)
{
    uint32_t i;

    if (func != NULL)
    {
        gsSSPFlashZoneCRC16Func = func;
        gsSSPFlashZoneLoopOk = 0U;
        for (i = 0U; i < eSSP_FLASHZONE_PARTITION_MAX; i++)
        {
            gsSSPFlashZoneLoopPartOk[i] = 0U;
            gsSSPFlashZoneLoop[i].Ready = 0U;
        }
    }
}

/**
 * @brief   Set optional lock callbacks for one LoopLite partition.
 * @param   partition FlashZone partition enum.
 * @param   lock Lock callback.
 * @param   unlock Unlock callback.
 * @return  RT_EOK on success, otherwise RT_ERROR.
 */
rt_err_t SSP_FLASHZONE_SetLockFunc(eSSP_FLASHZONE_PARTITION_ENUM partition,
                                   tSSP_FLASHZONE_LockFunc lock,
                                   tSSP_FLASHZONE_LockFunc unlock)
{
    if ((partition >= eSSP_FLASHZONE_PARTITION_MAX) || ((lock == NULL) != (unlock == NULL)))
    {
        return RT_ERROR;
    }

    if ((SSP_FLASHZONE_InitPartitions() != RT_EOK) ||
        (gSSP_FLASHZONE_PartitionList[partition].Usage != eSSP_FLASHZONE_USAGE_LOOP))
    {
        LOG_E("p%u lock", partition);
        return RT_ERROR;
    }

    gsSSPFlashZoneLock[partition] = lock;
    gsSSPFlashZoneUnlock[partition] = unlock;

    if (gsSSPFlashZoneLoop[partition].Ready != 0U)
    {
        gsSSPFlashZoneLoop[partition].Lock = lock;
        gsSSPFlashZoneLoop[partition].Unlock = unlock;
    }

    return RT_EOK;
}

/**
 * @brief   Initialize and validate the FlashZone partition table.
 * @return  RT_EOK on success, otherwise RT_ERROR.
 * @note    LoopLite partitions are scanned lazily by the first Loop API call for that partition.
 */
rt_err_t SSP_FLASHZONE_Init(void)
{
    if (gsSSPFlashZoneLoopOk != 0U)
    {
        return RT_EOK;
    }

    if (SSP_FLASHZONE_InitPartitions() != RT_EOK)
    {
        return RT_ERROR;
    }

    gsSSPFlashZoneLoopOk = 1U;
    return RT_EOK;
}

static rt_err_t SSP_FLASHZONE_RawRead(eSSP_FLASHZONE_PARTITION_ENUM partition,
                                      uint32_t offset,
                                      uint8_t *data,
                                      uint32_t len)
{
    const tSSP_FLASHZONE_Partition_t *cfg;
    const tSSP_FLASHZONE_Medium_t *port;
    uint32_t addr;
    uint32_t retry;

    if ((data == NULL) && (len != 0U))
    {
        return RT_ERROR;
    }

    if (SSP_FLASHZONE_CheckRange(partition, offset, len) != RT_EOK)
    {
        return RT_ERROR;
    }

    if (len == 0U)
    {
        return RT_EOK;
    }

    cfg = &gSSP_FLASHZONE_PartitionList[partition];
    port = SSP_FLASHZONE_GetMedium(cfg->Medium);
    if (port == NULL)
    {
        return RT_ERROR;
    }

    if (SSP_FLASHZONE_InitMedium(cfg->Medium) != RT_EOK)
    {
        LOG_E("p%u med%u", partition, cfg->Medium);
        return RT_ERROR;
    }

    addr = SSP_FLASHZONE_GetPhysicalAddr(partition, offset);
    for (retry = 0U; retry < SSP_FLASHZONE_IO_RETRY_MAX; retry++)
    {
        if (port->Read(addr, data, len) == 0)
        {
            return RT_EOK;
        }
    }

    return RT_ERROR;
}

static rt_err_t SSP_FLASHZONE_RawWrite(eSSP_FLASHZONE_PARTITION_ENUM partition,
                                       uint32_t offset,
                                       const uint8_t *data,
                                       uint32_t len)
{
    const tSSP_FLASHZONE_Partition_t *cfg;
    const tSSP_FLASHZONE_Medium_t *port;
    uint32_t addr;
    uint32_t retry;

    if ((data == NULL) && (len != 0U))
    {
        return RT_ERROR;
    }

    if (SSP_FLASHZONE_CheckRange(partition, offset, len) != RT_EOK)
    {
        return RT_ERROR;
    }

    if (len == 0U)
    {
        return RT_EOK;
    }

    cfg = &gSSP_FLASHZONE_PartitionList[partition];
    port = SSP_FLASHZONE_GetMedium(cfg->Medium);
    if (port == NULL)
    {
        return RT_ERROR;
    }

    if (SSP_FLASHZONE_InitMedium(cfg->Medium) != RT_EOK)
    {
        LOG_E("p%u med%u", partition, cfg->Medium);
        return RT_ERROR;
    }

    addr = SSP_FLASHZONE_GetPhysicalAddr(partition, offset);
    for (retry = 0U; retry < SSP_FLASHZONE_IO_RETRY_MAX; retry++)
    {
        if (port->Write(addr, data, len) == 0)
        {
            return RT_EOK;
        }
    }

    return RT_ERROR;
}

static rt_err_t SSP_FLASHZONE_RawErase(eSSP_FLASHZONE_PARTITION_ENUM partition, uint32_t offset, uint32_t len)
{
    const tSSP_FLASHZONE_Partition_t *cfg;
    const tSSP_FLASHZONE_Medium_t *port;
    uint32_t addr;
    uint32_t retry;

    if (SSP_FLASHZONE_CheckRange(partition, offset, len) != RT_EOK)
    {
        return RT_ERROR;
    }

    if ((len == 0U) || ((offset % gSSP_FLASHZONE_PartitionList[partition].UnitSize) != 0U) ||
        ((len % gSSP_FLASHZONE_PartitionList[partition].UnitSize) != 0U))
    {
        LOG_E("p%u erase", partition);
        return RT_ERROR;
    }

    cfg = &gSSP_FLASHZONE_PartitionList[partition];
    port = SSP_FLASHZONE_GetMedium(cfg->Medium);
    if (port == NULL)
    {
        return RT_ERROR;
    }

    if (SSP_FLASHZONE_InitMedium(cfg->Medium) != RT_EOK)
    {
        LOG_E("p%u med%u", partition, cfg->Medium);
        return RT_ERROR;
    }

    addr = SSP_FLASHZONE_GetPhysicalAddr(partition, offset);
    for (retry = 0U; retry < SSP_FLASHZONE_IO_RETRY_MAX; retry++)
    {
        if (port->Erase(addr, len) == 0)
        {
            return RT_EOK;
        }
    }

    return RT_ERROR;
}

rt_err_t SSP_FLASHZONE_DirectRead(eSSP_FLASHZONE_PARTITION_ENUM partition,
                                  uint32_t offset,
                                  uint8_t *data,
                                  uint32_t len)
{
    if (SSP_FLASHZONE_CheckDirectPartition(partition) != RT_EOK)
    {
        return RT_ERROR;
    }

    return SSP_FLASHZONE_RawRead(partition, offset, data, len);
}

rt_err_t SSP_FLASHZONE_DirectWrite(eSSP_FLASHZONE_PARTITION_ENUM partition,
                                   uint32_t offset,
                                   const uint8_t *data,
                                   uint32_t len)
{
    if (SSP_FLASHZONE_CheckDirectPartition(partition) != RT_EOK)
    {
        return RT_ERROR;
    }

    return SSP_FLASHZONE_RawWrite(partition, offset, data, len);
}

rt_err_t SSP_FLASHZONE_DirectErase(eSSP_FLASHZONE_PARTITION_ENUM partition, uint32_t offset, uint32_t len)
{
    if (SSP_FLASHZONE_CheckDirectPartition(partition) != RT_EOK)
    {
        return RT_ERROR;
    }

    return SSP_FLASHZONE_RawErase(partition, offset, len);
}

uint32_t SSP_FLASHZONE_GetSize(eSSP_FLASHZONE_PARTITION_ENUM partition)
{
    if ((partition >= eSSP_FLASHZONE_PARTITION_MAX) || (SSP_FLASHZONE_InitPartitions() != RT_EOK))
    {
        return 0U;
    }

    return SSP_FLASHZONE_GetPartitionSizeRaw(&gSSP_FLASHZONE_PartitionList[partition]);
}

uint32_t SSP_FLASHZONE_GetUnitSize(eSSP_FLASHZONE_PARTITION_ENUM partition)
{
    if ((partition >= eSSP_FLASHZONE_PARTITION_MAX) || (SSP_FLASHZONE_InitPartitions() != RT_EOK))
    {
        return 0U;
    }

    return gSSP_FLASHZONE_PartitionList[partition].UnitSize;
}

rt_err_t SSP_FLASHZONE_LoopWrite(eSSP_FLASHZONE_PARTITION_ENUM partition)
{
    const tSSP_FLASHZONE_Partition_t *cfg;

    if (SSP_FLASHZONE_CheckLoopRuntime(partition) != RT_EOK)
    {
        return RT_ERROR;
    }

    cfg = &gSSP_FLASHZONE_PartitionList[partition];
    return (LoopLite_Write(&gsSSPFlashZoneLoop[partition], cfg->Data) == LOOPLITE_OK) ? RT_EOK : RT_ERROR;
}

rt_err_t SSP_FLASHZONE_LoopReliableWrite(eSSP_FLASHZONE_PARTITION_ENUM partition)
{
    if (SSP_FLASHZONE_LoopWrite(partition) != RT_EOK)
    {
        return RT_ERROR;
    }

    return SSP_FLASHZONE_LoopWrite(partition);
}

uint32_t SSP_FLASHZONE_LoopRead(eSSP_FLASHZONE_PARTITION_ENUM partition, uint32_t index)
{
    const tSSP_FLASHZONE_Partition_t *cfg;

    if (SSP_FLASHZONE_CheckLoopRuntime(partition) != RT_EOK)
    {
        return 0U;
    }

    cfg = &gSSP_FLASHZONE_PartitionList[partition];
    return LoopLite_Read(&gsSSPFlashZoneLoop[partition], index, cfg->Data);
}

uint32_t SSP_FLASHZONE_LoopCount(eSSP_FLASHZONE_PARTITION_ENUM partition)
{
    if (SSP_FLASHZONE_CheckLoopRuntime(partition) != RT_EOK)
    {
        return 0U;
    }

    return LoopLite_Count(&gsSSPFlashZoneLoop[partition]);
}

static int32_t SSP_FLASHZONE_LoopReadPort(void *user, uint32_t offset, uint8_t *data, uint32_t len)
{
    eSSP_FLASHZONE_PARTITION_ENUM partition;

    if (user == NULL)
    {
        return LOOPLITE_ERROR;
    }

    partition = (eSSP_FLASHZONE_PARTITION_ENUM)(*(uint32_t *)user);
    return (SSP_FLASHZONE_RawRead(partition, offset, data, len) == RT_EOK) ? LOOPLITE_OK : LOOPLITE_ERROR;
}

static int32_t SSP_FLASHZONE_LoopWritePort(void *user, uint32_t offset, const uint8_t *data, uint32_t len)
{
    eSSP_FLASHZONE_PARTITION_ENUM partition;

    if (user == NULL)
    {
        return LOOPLITE_ERROR;
    }

    partition = (eSSP_FLASHZONE_PARTITION_ENUM)(*(uint32_t *)user);
    return (SSP_FLASHZONE_RawWrite(partition, offset, data, len) == RT_EOK) ? LOOPLITE_OK : LOOPLITE_ERROR;
}

static int32_t SSP_FLASHZONE_LoopErasePort(void *user, uint32_t offset, uint32_t len)
{
    eSSP_FLASHZONE_PARTITION_ENUM partition;

    if (user == NULL)
    {
        return LOOPLITE_ERROR;
    }

    partition = (eSSP_FLASHZONE_PARTITION_ENUM)(*(uint32_t *)user);
    return (SSP_FLASHZONE_RawErase(partition, offset, len) == RT_EOK) ? LOOPLITE_OK : LOOPLITE_ERROR;
}

#endif
