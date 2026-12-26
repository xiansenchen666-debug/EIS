/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            BSP_NORFLASH.c
 * @brief           Common SPI NOR Flash driver.
 * @details         Implements JEDEC ID read, 4KB sector erase, normal read and page program for standard 24-bit
 *                  address SPI NOR Flash devices.
 * @author          zhuyongjun@depower.com.cn
 * @version         V1.00
 * @date            2026-05-19
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#include <string.h>
#include "ProjectConfig.h"
#include "BSP_NORFLASH.h"
#include "MSP_SPI.h"

#define DBG_SECTION_NAME "NORFLASH"
#define DBG_LEVEL        DBG_LOG
#include <rtdbg.h>

const uint8_t gBspNORFLASH_Ver = (1u);

#ifdef BSP_USED_MODULE_NORFLASH

#ifndef MSP_USED_MODULE_SPI
#error "BSP_NORFLASH requires MSP_USED_MODULE_SPI"
#endif

#define BSP_NORFLASH_RW_CHUNK_SIZE      (32u)

/**
 * @brief   Shared SPI transaction buffers for NOR Flash read and page-program commands.
 * @note    These buffers are static to keep the N32G033 512-byte stack from being exhausted by FlashZone/LoopLite
 *          call chains. BSP_NORFLASH APIs are not reentrant.
 */
static uint8_t gsBSPNorFlashTxBuf[BSP_NORFLASH_RW_CHUNK_SIZE + 4u];
static uint8_t gsBSPNorFlashRxBuf[BSP_NORFLASH_RW_CHUNK_SIZE + 4u];

/**
 * @brief   Transfer one SPI frame with the configured NOR Flash bus.
 * @param   sendbuf     Transmit buffer.
 * @param   sendlen     Number of bytes to transmit.
 * @param   readbuf     Receive buffer.
 * @param   readlen     Number of bytes to receive.
 * @return  true on success, false on SPI timeout.
 */
static bool BSP_NORFLASH_Transfer(uint8_t* sendbuf, uint16_t sendlen, uint8_t* readbuf, uint16_t readlen)
{
    return MSP_SPI_Base_Transfer(BSP_NORFLASH_USED_SPI,
                                 sendbuf,
                                 sendlen,
                                 readbuf,
                                 readlen,
                                 NULL,
                                 BSP_NORFLASH_SPI_TIMEOUT_MS,
                                 0u);
}

/**
 * @brief   Read status register-1.
 * @param   status  Status register output.
 * @return  true on success, false on SPI timeout.
 */
static bool BSP_NORFLASH_ReadStatus(uint8_t* status)
{
    uint8_t tx[2] = {BSP_NORFLASH_CMD_READ_STATUS, BSP_NORFLASH_DUMMY_BYTE};
    uint8_t rx[2] = {0u, 0u};

    if (status == NULL)
    {
        return false;
    }

    if (!BSP_NORFLASH_Transfer(tx, sizeof(tx), rx, sizeof(rx)))
    {
        return false;
    }

    *status = rx[1];
    return true;
}

/**
 * @brief   Wait until the BUSY bit is cleared.
 * @param   timeout_ms  Timeout in milliseconds.
 * @return  true when ready, false on SPI timeout or wait timeout.
 */
static bool BSP_NORFLASH_WaitReady(uint32_t timeout_ms)
{
    uint8_t status;
    uint32_t start_tick = sys_gettick();

    do
    {
        if (!BSP_NORFLASH_ReadStatus(&status))
        {
            return false;
        }

        if ((status & BSP_NORFLASH_STATUS_BUSY) == 0u)
        {
            return true;
        }

        Delay_ms(1u);
    } while ((uint32_t)(sys_gettick() - start_tick) < timeout_ms);

    return false;
}

/**
 * @brief   Set the write-enable latch.
 * @return  true when WEL is set, false on SPI timeout.
 */
static bool BSP_NORFLASH_WriteEnable(void)
{
    uint8_t cmd = BSP_NORFLASH_CMD_WRITE_ENABLE;
    uint8_t status;

    if (!BSP_NORFLASH_Transfer(&cmd, sizeof(cmd), NULL, 0u))
    {
        return false;
    }

    if (!BSP_NORFLASH_ReadStatus(&status))
    {
        return false;
    }

    return ((status & BSP_NORFLASH_STATUS_WEL) != 0u);
}

/**
 * @brief   Initialize NOR Flash BSP and verify the configured device.
 * @return  true on success, false on SPI failure or unexpected JEDEC ID.
 */
bool BSP_NORFLASH_Init(void)
{
    uint32_t jedec_id;

    MSP_SPI_Init(BSP_NORFLASH_USED_SPI);
    jedec_id = BSP_NORFLASH_ReadModel();
    if (jedec_id == BSP_NORFLASH_INVALID_ID)
    {
				LOG_E("ID Read ERROR1");
        return false;
    }

#ifdef BSP_NORFLASH_CHECK_ID
    if (jedec_id != BSP_NORFLASH_CHECK_ID)
    {
				LOG_E("ID Read ERROR2");
        return false;
    }
#endif

    return true;
}

/**
 * @brief   Erase one 4KB sector.
 * @param   sector_addr  Sector start address.
 * @return  true on success, false on SPI timeout or erase timeout.
 */
static bool BSP_NORFLASH_EraseSector(uint32_t sector_addr)
{
    uint8_t tx[4];

    if (!BSP_NORFLASH_WriteEnable())
    {
        return false;
    }

    tx[0] = BSP_NORFLASH_CMD_SECTOR_ERASE_4K;
    tx[1] = (uint8_t)(sector_addr >> 16);
    tx[2] = (uint8_t)(sector_addr >> 8);
    tx[3] = (uint8_t)sector_addr;

    if (!BSP_NORFLASH_Transfer(tx, sizeof(tx), NULL, 0u))
    {
        return false;
    }

    return BSP_NORFLASH_WaitReady(BSP_NORFLASH_SECTOR_ERASE_TIMEOUT_MS);
}

uint32_t BSP_NORFLASH_ReadModel(void)
{
    uint8_t tx[4] = {BSP_NORFLASH_CMD_READ_JEDEC_ID,
                     BSP_NORFLASH_DUMMY_BYTE,
                     BSP_NORFLASH_DUMMY_BYTE,
                     BSP_NORFLASH_DUMMY_BYTE};
    uint8_t rx[4] = {0u, 0u, 0u, 0u};

    if (!BSP_NORFLASH_Transfer(tx, sizeof(tx), rx, sizeof(rx)))
    {
        return BSP_NORFLASH_INVALID_ID;
    }

    return (((uint32_t)rx[1] << 16) | ((uint32_t)rx[2] << 8) | (uint32_t)rx[3]);
}

bool BSP_NORFLASH_Erase(uint32_t addr, uint32_t len)
{
    uint32_t start_addr;
    uint32_t end_addr;
    uint32_t sector_addr;

    if (len == 0u)
    {
        return false;
    }

    end_addr = addr + len - 1u;
    if (end_addr < addr)
    {
        return false;
    }

    start_addr = addr - (addr % BSP_NORFLASH_SECTOR_SIZE);
    sector_addr = start_addr;

    while (sector_addr <= end_addr)
    {
        if (!BSP_NORFLASH_EraseSector(sector_addr))
        {
            return false;
        }

        sector_addr += BSP_NORFLASH_SECTOR_SIZE;
        if (sector_addr < start_addr)
        {
            return false;
        }
    }

    return true;
}

bool BSP_NORFLASH_ReadData(uint32_t addr, uint8_t* data, uint32_t len)
{
    uint32_t offset = 0u;
    uint32_t remain;
    uint16_t chunk;

    if ((data == NULL) && (len > 0u))
    {
        return false;
    }

    while (offset < len)
    {
        remain = len - offset;
        if (remain > BSP_NORFLASH_RW_CHUNK_SIZE)
        {
            chunk = BSP_NORFLASH_RW_CHUNK_SIZE;
        }
        else
        {
            chunk = (uint16_t)remain;
        }

        gsBSPNorFlashTxBuf[0] = BSP_NORFLASH_CMD_READ_DATA;
        gsBSPNorFlashTxBuf[1] = (uint8_t)((addr + offset) >> 16);
        gsBSPNorFlashTxBuf[2] = (uint8_t)((addr + offset) >> 8);
        gsBSPNorFlashTxBuf[3] = (uint8_t)(addr + offset);

        if (!BSP_NORFLASH_Transfer(gsBSPNorFlashTxBuf,
                                   4u,
                                   gsBSPNorFlashRxBuf,
                                   (uint16_t)(4u + chunk)))
        {
            return false;
        }

        memcpy(&data[offset], &gsBSPNorFlashRxBuf[4], chunk);
        offset += chunk;
    }

    return true;
}

bool BSP_NORFLASH_WriteData(uint32_t addr, const uint8_t* data, uint32_t len)
{
    uint32_t offset = 0u;
    uint32_t remain;
    uint16_t chunk;
    uint16_t page_remain;

    if ((data == NULL) && (len > 0u))
    {
        return false;
    }

    while (offset < len)
    {
        remain = len - offset;
        page_remain = (uint16_t)(BSP_NORFLASH_PAGE_SIZE - ((addr + offset) % BSP_NORFLASH_PAGE_SIZE));
        if (remain > page_remain)
        {
            chunk = page_remain;
        }
        else
        {
            chunk = (uint16_t)remain;
        }

        if (chunk > BSP_NORFLASH_RW_CHUNK_SIZE)
        {
            chunk = BSP_NORFLASH_RW_CHUNK_SIZE;
        }

        gsBSPNorFlashTxBuf[0] = BSP_NORFLASH_CMD_PAGE_PROGRAM;
        gsBSPNorFlashTxBuf[1] = (uint8_t)((addr + offset) >> 16);
        gsBSPNorFlashTxBuf[2] = (uint8_t)((addr + offset) >> 8);
        gsBSPNorFlashTxBuf[3] = (uint8_t)(addr + offset);
        memcpy(&gsBSPNorFlashTxBuf[4], &data[offset], chunk);

        if (!BSP_NORFLASH_WriteEnable())
        {
            return false;
        }

        if (!BSP_NORFLASH_Transfer(gsBSPNorFlashTxBuf, (uint16_t)(4u + chunk), NULL, 0u))
        {
            return false;
        }

        if (!BSP_NORFLASH_WaitReady(BSP_NORFLASH_PAGE_PROGRAM_TIMEOUT_MS))
        {
            return false;
        }

        offset += chunk;
    }

    return true;
}

/**
 * @brief   Initialize NOR Flash for the standard FlashZone medium interface.
 * @return  0 on success, otherwise -1.
 */
int32_t BSP_NORFLASH_ZoneInit(void)
{
    return (BSP_NORFLASH_Init() == true) ? 0 : -1;
}

/**
 * @brief   Read NOR Flash through the standard FlashZone medium interface.
 * @param   addr NOR Flash chip offset.
 * @param   data Destination buffer.
 * @param   len Byte length.
 * @return  0 on success, otherwise -1.
 */
int32_t BSP_NORFLASH_ZoneRead(uint32_t addr, uint8_t *data, uint32_t len)
{
    return (BSP_NORFLASH_ReadData(addr, data, len) == true) ? 0 : -1;
}

/**
 * @brief   Write NOR Flash through the standard FlashZone medium interface.
 * @param   addr NOR Flash chip offset.
 * @param   data Source buffer.
 * @param   len Byte length.
 * @return  0 on success, otherwise -1.
 */
int32_t BSP_NORFLASH_ZoneWrite(uint32_t addr, const uint8_t *data, uint32_t len)
{
    return (BSP_NORFLASH_WriteData(addr, data, len) == true) ? 0 : -1;
}

/**
 * @brief   Erase NOR Flash through the standard FlashZone medium interface.
 * @param   addr NOR Flash chip offset.
 * @param   len Byte length.
 * @return  0 on success, otherwise -1.
 */
int32_t BSP_NORFLASH_ZoneErase(uint32_t addr, uint32_t len)
{
    return (BSP_NORFLASH_Erase(addr, len) == true) ? 0 : -1;
}

#endif
