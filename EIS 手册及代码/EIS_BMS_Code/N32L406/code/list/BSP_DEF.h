/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            BSP_DEF.h
 * @brief           None.
 * @details         no details
 * @attention       no attention
 * @author          zhuyongjun@depower.com.cn
 * @version         V2.00
 * @date            2024-11-23
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
 
#ifndef __BSP_DEF_H__
#define __BSP_DEF_H__

#include "MSP_INIT_LIST.h"
// <<< Use Configuration Wizard in Context Menu >>>

// <h>************************ IP5356 ************************

// <c1>Using BSP IP5356 Module
// <i>是否使用IP5356模块
//#define BSP_USED_MODULE_IP5356
// </c>

//  <s>Using MSP MI2C Enum
//  <i>用到的MSP MI2C模块枚举号
#define BSP_IP5356_USED_MI2C eMSP_MI2C_IP

//  <s>INT Pin Using MSP GPIO Enum
//  <i>IP5356的INT管脚用到的GPIO枚举号
#define BSP_IP5356_USED_INTGPIO eMSP_GPIO_IP5356INT
// </h>

// <h>************************ NORFLASH ************************

// <c1>Using BSP NORFLASH Module
// <i>是否使用外部NORFLASH模块
#define BSP_USED_MODULE_NORFLASH
// </c>

//  <s>NORFLASH Using SPI Enum
//  <i>NORFLASH用到的SPI枚举号
#define BSP_NORFLASH_USED_SPI eMSP_SPI_FLASH

//  <o>NORFLASH JEDEC ID<0x000000-0xFFFFFF>
//  <i>当前25Q16实测JEDEC ID为0x686015
#define BSP_NORFLASH_CHECK_ID 0x686015

#define BSP_NORFLASH_TOTAL_SIZE 0x200000
#define BSP_NORFLASH_PAGE_SIZE 256
#define BSP_NORFLASH_SECTOR_SIZE 4096
//#define BSP_NORFLASH_TEST_ENABLE
#define BSP_NORFLASH_TEST_ADDR 0x000000
#define BSP_NORFLASH_TEST_PERIOD_MS 1000


// </h>


// <h>************************ ST7735S ************************

// <c1>Using BSP ST7735S Module
// <i>是否使用ST7735S TFT屏幕模块
//#define BSP_USED_MODULE_ST7735S
// </c>

//  <s>ST7735S Using SPI Enum
//  <i>ST7735S复用的SPI枚举号
//#define BSP_ST7735S_USED_SPI

//  <o>ST7735S Width<1-320>
//  <i>屏幕宽度
#ifdef BSP_ST7735S_WIDTH
#undef BSP_ST7735S_WIDTH
#endif
#define BSP_ST7735S_WIDTH 120

//  <o>ST7735S Height<1-320>
//  <i>屏幕高度
#ifdef BSP_ST7735S_HEIGHT
#undef BSP_ST7735S_HEIGHT
#endif
#define BSP_ST7735S_HEIGHT 240

//  <o>ST7735S X Offset<0-255>
//  <i>屏幕X方向GRAM偏移
#ifdef BSP_ST7735S_X_OFFSET
#undef BSP_ST7735S_X_OFFSET
#endif
#define BSP_ST7735S_X_OFFSET 24

//  <o>ST7735S Y Offset<0-255>
//  <i>屏幕Y方向GRAM偏移
#ifdef BSP_ST7735S_Y_OFFSET
#undef BSP_ST7735S_Y_OFFSET
#endif
#define BSP_ST7735S_Y_OFFSET 0

//  <s>ST7735S DC Port
//  <i>命令/数据切换GPIO端口
#define BSP_ST7735S_DC_PORT 'A'

//  <o>ST7735S DC Pin<0-15>
//  <i>命令/数据切换GPIO引脚
#define BSP_ST7735S_DC_PIN 10

//  <s>ST7735S RESET Port
//  <i>复位GPIO端口
#define BSP_ST7735S_RESET_PORT 'B'

//  <o>ST7735S RESET Pin<0-15>
//  <i>复位GPIO引脚
#define BSP_ST7735S_RESET_PIN 6

//  <s>ST7735S Backlight Port
//  <i>背光GPIO端口
#define BSP_ST7735S_BL_PORT 'B'

//  <o>ST7735S Backlight Pin<0-15>
//  <i>背光GPIO引脚
#define BSP_ST7735S_BL_PIN 7

#if 0
#define BSP_ST7735S_TEST_ENABLE
#endif

// </h>




// <h>************************ KEY ************************
// <c1>Using BSP KEY Module
// <i>是否使用KEY模块
//#define BSP_USED_MODULE_KEY
// </c>

// <o>Short press start time<20-500>
//  <i>短按基础判断时间,单位ms,可以认为是按键滤波时间 Default: 30
#define BSP_KEY_SHORT_STARTTIME     (30)

// <o>Long press start time<2000-5000>
//  <i>长按基础判断时间,单位ms,可以认为短按start到此时间均为短按弹起触发时间 Default: 2000
#define BSP_KEY_LONG_STARTTIME     (2000)

// </h>


// <<< end of configuration section >>>

#endif
