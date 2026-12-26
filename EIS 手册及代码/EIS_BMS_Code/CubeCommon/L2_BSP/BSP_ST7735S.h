/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            BSP_ST7735S.h
 * @brief           ST7735S 120x240 TFT driver API.
 * @details         Uses SPI plus CS, DC, RESET and backlight control pins.
 * @author          zhuyongjun@depower.com.cn
 * @version         V1.00
 * @date            2026-05-19
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
#ifndef _BSP_ST7735S_H_
#define _BSP_ST7735S_H_

#include <stdint.h>
#include "BSP_DEF.h"
#include "BSP_ST7735S_TYPE.h"

#ifdef BSP_USED_MODULE_ST7735S

/**
 * @brief   Initialize ST7735S GPIO, SPI and LCD controller.
 */
extern void BSP_ST7735S_Init(void);

/**
 * @brief   Get ST7735S initialization state.
 * @return  1 when initialized, otherwise 0.
 */
extern uint8_t BSP_ST7735S_IsReady(void);

/**
 * @brief   Set drawing window.
 * @param   x0  Window start x.
 * @param   y0  Window start y.
 * @param   x1  Window end x.
 * @param   y1  Window end y.
 */
extern void BSP_ST7735S_SetWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);

/**
 * @brief   Fill entire screen with one RGB565 color.
 * @param   color  RGB565 color.
 */
extern void BSP_ST7735S_FillColor(uint16_t color);

/**
 * @brief   Write repeated RGB565 pixels to the current RAM write window.
 * @param   color   RGB565 color.
 * @param   repeat  Number of pixels to write.
 */
extern void BSP_ST7735S_WriteColorRepeat(uint16_t color, uint32_t repeat);

#ifdef BSP_ST7735S_TEST_ENABLE
/**
 * @brief   Run the three-color full-screen refresh demo.
 */
extern void BSP_ST7735S_TestProcess(void);
#endif

/**
 * @brief   Write one command byte.
 * @param   cmd  ST7735S command.
 */
extern void BSP_ST7735S_WriteCmd(uint8_t cmd);

/**
 * @brief   Write one data byte.
 * @param   data  Command data.
 */
extern void BSP_ST7735S_WriteData(uint8_t data);

/**
 * @brief   Write raw data bytes to the current RAM/write context.
 * @param   data  Data buffer.
 * @param   len   Data length.
 */
extern void BSP_ST7735S_WriteDataBuffer(const uint8_t* data, uint16_t len);

#endif
#endif
