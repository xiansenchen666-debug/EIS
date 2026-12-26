/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            BSP_NORFLASH_TYPE.h
 * @brief           Common SPI NOR Flash command and timing definitions.
 * @details         The command set follows JEDEC-compatible serial NOR Flash devices such as W25Q series parts.
 * @author          zhuyongjun@depower.com.cn
 * @version         V1.00
 * @date            2026-05-19
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
#ifndef _BSP_NORFLASH_TYPE_H_
#define _BSP_NORFLASH_TYPE_H_

#define BSP_NORFLASH_CMD_WRITE_ENABLE       (0x06u)
#define BSP_NORFLASH_CMD_READ_STATUS        (0x05u)
#define BSP_NORFLASH_CMD_PAGE_PROGRAM       (0x02u)
#define BSP_NORFLASH_CMD_READ_DATA          (0x03u)
#define BSP_NORFLASH_CMD_READ_JEDEC_ID      (0x9Fu)
#define BSP_NORFLASH_CMD_SECTOR_ERASE_4K    (0x20u)

#define BSP_NORFLASH_STATUS_BUSY            (0x01u)
#define BSP_NORFLASH_STATUS_WEL             (0x02u)

#define BSP_NORFLASH_INVALID_ID             (0xFFFFFFFFu)
#define BSP_NORFLASH_DUMMY_BYTE             (0xFFu)
#define BSP_NORFLASH_READ_CHUNK_SIZE        (128u)
#define BSP_NORFLASH_SPI_TIMEOUT_MS         (10u)
#define BSP_NORFLASH_PAGE_PROGRAM_TIMEOUT_MS (1000u)
#define BSP_NORFLASH_SECTOR_ERASE_TIMEOUT_MS (5000u)

#ifndef BSP_NORFLASH_PAGE_SIZE
#define BSP_NORFLASH_PAGE_SIZE              (256u)
#endif

#ifndef BSP_NORFLASH_SECTOR_SIZE
#define BSP_NORFLASH_SECTOR_SIZE            (4096u)
#endif

#endif
