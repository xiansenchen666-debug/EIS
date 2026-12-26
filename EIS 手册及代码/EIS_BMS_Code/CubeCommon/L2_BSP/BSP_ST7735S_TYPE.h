/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            BSP_ST7735S_TYPE.h
 * @brief           ST7735S TFT driver constants.
 * @details         Defines RGB565 colors, display commands and default 120x240 panel geometry.
 * @author          zhuyongjun@depower.com.cn
 * @version         V1.00
 * @date            2026-05-19
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
#ifndef _BSP_ST7735S_TYPE_H_
#define _BSP_ST7735S_TYPE_H_

/**
 * @brief   Basic RGB565 color constants used by the ST7735S BSP self-test.
 */
#define BSP_ST7735S_COLOR_RED        (0xF800u)
#define BSP_ST7735S_COLOR_GREEN      (0x07E0u)
#define BSP_ST7735S_COLOR_BLUE       (0x001Fu)
#define BSP_ST7735S_COLOR_BLACK      (0x0000u)
#define BSP_ST7735S_COLOR_WHITE      (0xFFFFu)

/** @brief Software reset. */
#define BSP_ST7735S_CMD_SWRESET      (0x01u)

/** @brief Sleep out, starts oscillator, DC/DC and panel scanning. */
#define BSP_ST7735S_CMD_SLEEP_OUT    (0x11u)

/** @brief Normal display mode on, exits partial mode. */
#define BSP_ST7735S_CMD_NORMAL_ON    (0x13u)

/** @brief Display on, enables frame-memory output to the panel. */
#define BSP_ST7735S_CMD_DISPLAY_ON   (0x29u)

/** @brief Column address set, defines XS/XE for later RAMWR commands. */
#define BSP_ST7735S_CMD_CASET        (0x2Au)

/** @brief Row address set, defines YS/YE for later RAMWR commands. */
#define BSP_ST7735S_CMD_RASET        (0x2Bu)

/** @brief Memory write, streams pixel data into the selected address window. */
#define BSP_ST7735S_CMD_RAMWR        (0x2Cu)

/** @brief Memory data access control, controls address order and RGB/BGR order. */
#define BSP_ST7735S_CMD_MADCTL       (0x36u)

/** @brief Interface pixel format, 0x05 selects RGB565 16-bit/pixel writes. */
#define BSP_ST7735S_CMD_COLMOD       (0x3Au)

/** @brief Frame rate control for normal full-color mode. */
#define BSP_ST7735S_CMD_FRMCTR1      (0xB1u)

/** @brief Frame rate control for idle 8-color mode. */
#define BSP_ST7735S_CMD_FRMCTR2      (0xB2u)

/** @brief Frame rate control for partial full-color mode. */
#define BSP_ST7735S_CMD_FRMCTR3      (0xB3u)

/** @brief Display inversion control. */
#define BSP_ST7735S_CMD_INVCTR       (0xB4u)

/** @brief Power control 1, sets AVDD/GVDD/GVCL and booster mode. */
#define BSP_ST7735S_CMD_PWCTR1       (0xC0u)

/** @brief Power control 2, sets VGH/VGL level. */
#define BSP_ST7735S_CMD_PWCTR2       (0xC1u)

/** @brief Power control 3, sets normal-mode op-amp current and booster cycle. */
#define BSP_ST7735S_CMD_PWCTR3       (0xC2u)

/** @brief Power control 4, sets idle-mode op-amp current and booster cycle. */
#define BSP_ST7735S_CMD_PWCTR4       (0xC3u)

/** @brief Power control 5, sets partial-mode op-amp current and booster cycle. */
#define BSP_ST7735S_CMD_PWCTR5       (0xC4u)

/** @brief VCOM control 1. */
#define BSP_ST7735S_CMD_VMCTR1       (0xC5u)

/** @brief Gamma correction, positive polarity. */
#define BSP_ST7735S_CMD_GMCTRP1      (0xE0u)

/** @brief Gamma correction, negative polarity. */
#define BSP_ST7735S_CMD_GMCTRN1      (0xE1u)

/** @brief MADCTL D7, row address order: 1 maps y=0 to the physical bottom edge. */
#define BSP_ST7735S_MADCTL_MY        (0x80u)

/** @brief MADCTL D6, column address order: 1 mirrors the X direction. */
#define BSP_ST7735S_MADCTL_MX        (0x40u)

/** @brief MADCTL D5, row/column exchange. */
#define BSP_ST7735S_MADCTL_MV        (0x20u)

/** @brief MADCTL D4, LCD vertical refresh order: 0 top-to-bottom, 1 bottom-to-top. */
#define BSP_ST7735S_MADCTL_ML        (0x10u)

/** @brief MADCTL D3, color filter order: 0 RGB, 1 BGR. */
#define BSP_ST7735S_MADCTL_BGR       (0x08u)

/** @brief MADCTL D2, LCD horizontal refresh order: 0 left-to-right, 1 right-to-left. */
#define BSP_ST7735S_MADCTL_MH        (0x04u)

#define BSP_ST7735S_FILL_CHUNK_PIXELS (64u)
#define BSP_ST7735S_SPI_TIMEOUT_MS    (100u)

#ifndef BSP_ST7735S_TEST_PROCESS_PERIOD_MS
#define BSP_ST7735S_TEST_PROCESS_PERIOD_MS (20u)
#endif

#ifndef BSP_ST7735S_TEST_COLOR_PERIOD_MS
#define BSP_ST7735S_TEST_COLOR_PERIOD_MS   (500u)
#endif

#ifndef BSP_ST7735S_WIDTH
#define BSP_ST7735S_WIDTH            (120u)
#endif

#ifndef BSP_ST7735S_HEIGHT
#define BSP_ST7735S_HEIGHT           (240u)
#endif

#ifndef BSP_ST7735S_X_OFFSET
#define BSP_ST7735S_X_OFFSET         (24u)
#endif

#ifndef BSP_ST7735S_Y_OFFSET
#define BSP_ST7735S_Y_OFFSET         (0u)
#endif

#ifndef BSP_ST7735S_MADCTL
#define BSP_ST7735S_MADCTL           (BSP_ST7735S_MADCTL_MY | BSP_ST7735S_MADCTL_MX | BSP_ST7735S_MADCTL_BGR)
#endif

#ifndef BSP_ST7735S_PIXEL_FORMAT
#define BSP_ST7735S_PIXEL_FORMAT     (0x05u)
#endif

#endif
