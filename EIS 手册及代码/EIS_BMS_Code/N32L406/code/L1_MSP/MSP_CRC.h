/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            MSP_CRC.h
 * @brief           None.
 * @details         no details
 * @attention       no attention
 * @author          zhuyongjun@depower.com.cn
 * @version         V2.00
 * @date            2024-11-23
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
#ifndef _MSP_CRC_H_
#define _MSP_CRC_H_

#include "MSP_INIT_LIST.h"

/*******************************************************************************************************************
 * @name      : MSP_CRC_16_XMODEM
 * @brief     ：连续计算CRC16-CCITT值
 * @author    ：zhuyongjun
 *******************************************************************************************************************/
extern uint16_t MSP_CRC_16_XMODEM(uint16_t init, uint8_t* data, uint32_t length);

/*******************************************************************************************************************
 * @name      : MSP_CRC_16_XMODEM_Byte
 * @brief     ：单字节计算CRC16-CCITT值
 * @author    ：zhuyongjun
 *******************************************************************************************************************/
extern uint16_t MSP_CRC_16_XMODEM_Byte(uint16_t crc, uint8_t data);

/*******************************************************************************************************************
 * @name      : MSP_CRC_8_Calc
 * @brief     ：输入初始化的计算CRC8值
 * @author    ：zhuyongjun
 *******************************************************************************************************************/
extern uint8_t MSP_CRC_8_Calc(uint8_t Data, uint8_t InitVal);
extern unsigned char MSP_CRC_8(uint8_t InitVal,uint8_t* buff,uint16_t len);

/*******************************************************************************************************************
 * @name      : MSP_CRC_32
 * @brief     ：输入初始化的计算CRC32值
 * @note      ：N32G033无硬件CRC外设, 此函数不可用
 * @author    ：zhuyongjun
 *******************************************************************************************************************/
#ifdef MSP_USED_HW_CRC32
extern unsigned int MSP_CRC_32(unsigned int InitValue,unsigned int* buff,unsigned int len);
#endif

/*******************************************************************************************************************
 * @name      : MSP_CRC_Checksum
 * @brief     ：计算求和值
 * @author    ：zhuyongjun
 *******************************************************************************************************************/
extern uint32_t MSP_CRC_Checksum(uint16_t init,uint8_t* data, uint32_t length);

#endif
