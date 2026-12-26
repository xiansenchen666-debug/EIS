/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            MSP_SPI.h
 * @brief           None.
 * @details         no details
 * @attention       no attention
 * @author          zhuyongjun@depower.com.cn
 * @version         V2.00
 * @date            2024-12-04
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
#ifndef _MSP_SPI_H_
#define _MSP_SPI_H_

#include "MSP_DEF.h"
#include "MSP_INIT_LIST.h"

#ifdef MSP_USED_MODULE_SPI

/*******************************************************************************************************************
 * @brief      MSP_SPI_Init
 * @attention  SPI模块初始化.
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern void MSP_SPI_Init(eMSP_SPI_ENUM UserSPI);

/*******************************************************************************************************************
 * @brief      MSP_SPI_DeInit
 * @attention  SPI模块反初始化.
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern void MSP_SPI_DeInit(eMSP_SPI_ENUM UserSPI);

/*******************************************************************************************************************
 * @brief      MSP_SPI_SendAndRead
 * @attention  SPI模块阻塞方式发送并接收多字节.
 *             若 sendlen/readlen 不相等, 另一侧自动补 dummy 字节.
 * @param      callback  阻塞收发完成后的同步回调, 可为NULL
 * @param      timeout_ms  单次事务超时
 * @param      block_ms    兼容保留参数, 阻塞模式下不使用
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern bool MSP_SPI_Base_Transfer(
    eMSP_SPI_ENUM UserSPI,
    uint8_t* sendbuf,
    uint16_t sendlen,
    uint8_t* readbuf,
    uint16_t readlen,
    void (*callback)(void),
    uint16_t timeout_ms,
    uint16_t block_ms
);

/**
 * @brief      SPI write-only fast transfer.
 * @param      UserSPI     SPI resource enum.
 * @param      sendbuf     Byte stream to transmit.
 * @param      sendlen     Number of bytes to transmit.
 * @param      timeout_ms  Polling timeout in milliseconds.
 * @return     true when all bytes are sent and SPI bus becomes idle.
 * @note       This path is intended for ST7735S-style display writes. It temporarily uses single-line TX mode and
 *             writes SPI registers directly to reduce software overhead.
 */
extern bool MSP_SPI_FastWrite(eMSP_SPI_ENUM UserSPI, const uint8_t* sendbuf, uint16_t sendlen, uint16_t timeout_ms);

/**
 * @brief      SPI write-only fast transfer for repeated RGB565 pixels.
 * @param      UserSPI     SPI resource enum.
 * @param      byte0       First byte in the repeated two-byte pattern.
 * @param      byte1       Second byte in the repeated two-byte pattern.
 * @param      repeat      Number of two-byte pattern repetitions.
 * @param      timeout_ms  Polling timeout in milliseconds.
 * @return     true when all bytes are sent and SPI bus becomes idle.
 * @note       This is optimized for ST7735S fill operations.
 */
extern bool MSP_SPI_FastWriteRepeat2(eMSP_SPI_ENUM UserSPI,
                                     uint8_t byte0,
                                     uint8_t byte1,
                                     uint32_t repeat,
                                     uint16_t timeout_ms);

#endif
#endif
