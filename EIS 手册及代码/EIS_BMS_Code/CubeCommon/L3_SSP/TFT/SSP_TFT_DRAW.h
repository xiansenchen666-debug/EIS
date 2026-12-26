/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            SSP_TFT_DRAW.h
 * @brief           TFT drawing service API.
 * @details         Provides physical-coordinate drawing, image resources, QRCode, ring and scalable bitmap-font text
 *                  rendering through the selected TFT BSP backend.
 * @author          Codex
 * @version         V1.00
 * @date            2026-05-20
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
#ifndef __SSP_TFT_DRAW_H__
#define __SSP_TFT_DRAW_H__

#include <stdint.h>
#include "SSP_DEF.h"
#include "BSP_ST7735S.h"

#ifdef SSP_USED_MODULE_TFT_DRAW

/**
 * @brief   Common RGB565 color constants for TFT drawing APIs.
 */
#define SSP_TFT_DRAW_COLOR_BLACK         (0x0000u)
#define SSP_TFT_DRAW_COLOR_NAVY         (0x000Fu)
#define SSP_TFT_DRAW_COLOR_DARK_GREEN   (0x03E0u)
#define SSP_TFT_DRAW_COLOR_DARK_CYAN    (0x03EFu)
#define SSP_TFT_DRAW_COLOR_MAROON       (0x7800u)
#define SSP_TFT_DRAW_COLOR_PURPLE       (0x780Fu)
#define SSP_TFT_DRAW_COLOR_OLIVE        (0x7BE0u)
#define SSP_TFT_DRAW_COLOR_LIGHT_GRAY   (0xC618u)
#define SSP_TFT_DRAW_COLOR_DARK_GRAY    (0x7BEFu)
#define SSP_TFT_DRAW_COLOR_BLUE         (0x001Fu)
#define SSP_TFT_DRAW_COLOR_GREEN        (0x07E0u)
#define SSP_TFT_DRAW_COLOR_CYAN         (0x07FFu)
#define SSP_TFT_DRAW_COLOR_RED          (0xF800u)
#define SSP_TFT_DRAW_COLOR_MAGENTA      (0xF81Fu)
#define SSP_TFT_DRAW_COLOR_YELLOW       (0xFFE0u)
#define SSP_TFT_DRAW_COLOR_WHITE        (0xFFFFu)
#define SSP_TFT_DRAW_COLOR_ORANGE       (0xFD20u)
#define SSP_TFT_DRAW_COLOR_GREEN_YELLOW (0xAFE5u)

/**
 * @brief   Default opaque background used by SSP_TFT_DRAW_DrawRing().
 */
#ifndef SSP_TFT_DRAW_RING_DEFAULT_BG_COLOR
#define SSP_TFT_DRAW_RING_DEFAULT_BG_COLOR SSP_TFT_DRAW_COLOR_BLACK
#endif

/**
 * @brief   4bpp brightness-indexed image descriptor.
 * @note    Data index 0 is caller-selected background, indexes 1 to 15 are light-to-dark icon shades.
 */
typedef struct
{
    uint16_t Width;
    uint16_t Height;
    const uint8_t* Data;
    uint32_t DataSize;
} tSSPTFTDrawImage4Bpp_t;

/**
 * @brief   8bpp brightness-indexed image descriptor.
 * @note    Data index 0 is caller-selected background, indexes 1 to 255 are light-to-dark icon shades.
 */
typedef struct
{
    uint16_t Width;
    uint16_t Height;
    const uint8_t* Data;
    uint32_t DataSize;
} tSSPTFTDrawImage8Bpp_t;

/**
 * @brief   1bpp indexed image descriptor reserved for monochrome resources.
 */
typedef struct
{
    uint16_t Width;
    uint16_t Height;
    const uint8_t* Data;
    uint32_t DataSize;
} tSSPTFTDrawImage1Bpp_t;

/**
 * @brief   Standard 4bpp icon color maps.
 */
typedef enum
{
    eSSP_TFT_DRAW_IMAGE_MAP_RED = 0,
    eSSP_TFT_DRAW_IMAGE_MAP_GREEN,
    eSSP_TFT_DRAW_IMAGE_MAP_BLUE,
    eSSP_TFT_DRAW_IMAGE_MAP_YELLOW,
    eSSP_TFT_DRAW_IMAGE_MAP_ORANGE,
    eSSP_TFT_DRAW_IMAGE_MAP_CYAN,
    eSSP_TFT_DRAW_IMAGE_MAP_MAGENTA,
    eSSP_TFT_DRAW_IMAGE_MAP_WHITE,
    eSSP_TFT_DRAW_IMAGE_MAP_GRAY,
    eSSP_TFT_DRAW_IMAGE_MAP_BLACK,
    eSSP_TFT_DRAW_IMAGE_MAP_MAX
} eSSPTFTDrawImage4BppMap_t;

/**
 * @brief   Standard 8bpp icon color formulas.
 */
typedef enum
{
    eSSP_TFT_DRAW_IMAGE_8BPP_MAP_RED = 0,
    eSSP_TFT_DRAW_IMAGE_8BPP_MAP_GREEN,
    eSSP_TFT_DRAW_IMAGE_8BPP_MAP_MAX
} eSSPTFTDrawImage8BppMap_t;

/**
 * @brief   Initialize TFT drawing service.
 */
extern void SSP_TFT_DRAW_Init(void);

/**
 * @brief   Fill the whole screen with one RGB565 color.
 * @param   color  RGB565 color.
 */
extern void SSP_TFT_DRAW_FillColor(uint16_t color);

/**
 * @brief   Fill one physical LCD area with one RGB565 color.
 * @param   x0     Physical area start x.
 * @param   y0     Physical area start y.
 * @param   x1     Physical area end x.
 * @param   y1     Physical area end y.
 * @param   color  RGB565 color.
 */
extern void SSP_TFT_DRAW_FillArea(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color);

/**
 * @brief   Draw one 4bpp brightness-indexed image with a standard color map.
 * @param   x          Image left coordinate.
 * @param   y          Image top coordinate.
 * @param   image      4bpp brightness-indexed image descriptor.
 * @param   bg_color   Color used by source index 0.
 * @param   map_type   Standard map used by source indexes 1 to 15.
 * @return  1 on success, otherwise 0.
 * @note    Pixel data uses high nibble first, low nibble second.
 */
extern uint8_t SSP_TFT_DRAW_DrawImage4Bpp(uint16_t x,
                                          uint16_t y,
                                          const tSSPTFTDrawImage4Bpp_t* image,
                                          uint16_t bg_color,
                                          eSSPTFTDrawImage4BppMap_t map_type);

/**
 * @brief   Draw one 4bpp brightness-indexed image with a caller-provided color map.
 * @param   x          Image left coordinate.
 * @param   y          Image top coordinate.
 * @param   image      4bpp brightness-indexed image descriptor.
 * @param   bg_color   Color used by source index 0.
 * @param   color_map  Color table for source indexes 1 to 15; element 0 is ignored.
 * @return  1 on success, otherwise 0.
 * @note    The color table must contain 16 16-bit panel colors.
 */
extern uint8_t SSP_TFT_DRAW_DrawImage4BppWithMap(uint16_t x,
                                                 uint16_t y,
                                                 const tSSPTFTDrawImage4Bpp_t* image,
                                                 uint16_t bg_color,
                                                 const uint16_t color_map[16]);

/**
 * @brief   Draw one 8bpp brightness-indexed image with a standard color formula.
 * @param   x          Image left coordinate.
 * @param   y          Image top coordinate.
 * @param   image      8bpp brightness-indexed image descriptor.
 * @param   bg_color   Color used by source index 0.
 * @param   map_type   Standard formula used by source indexes 1 to 255.
 * @return  1 on success, otherwise 0.
 * @note    Pixel data stores one brightness index per pixel.
 */
extern uint8_t SSP_TFT_DRAW_DrawImage8Bpp(uint16_t x,
                                          uint16_t y,
                                          const tSSPTFTDrawImage8Bpp_t* image,
                                          uint16_t bg_color,
                                          eSSPTFTDrawImage8BppMap_t map_type);

/**
 * @brief   Draw one 1bpp indexed image.
 * @param   x          Image left coordinate.
 * @param   y          Image top coordinate.
 * @param   image      1bpp indexed image descriptor.
 * @param   bg_color   Color used by source bit 0.
 * @param   fg_color   Color used by source bit 1.
 * @return  1 on success, otherwise 0.
 * @note    Pixel data uses MSB first.
 */
extern uint8_t SSP_TFT_DRAW_DrawImage1Bpp(uint16_t x,
                                          uint16_t y,
                                          const tSSPTFTDrawImage1Bpp_t* image,
                                          uint16_t bg_color,
                                          uint16_t fg_color);

/**
 * @brief   Draw a Gilroy bitmap-font text string.
 * @param   x           Text left coordinate.
 * @param   y           Text top coordinate.
 * @param   text        UTF-8 text string.
 * @param   font_size   Requested font size in pixels.
 * @param   bg_color    Character-cell background RGB565 color.
 * @param   text_color  Character foreground RGB565 color.
 * @return  1 on success, otherwise 0.
 */
extern uint8_t SSP_TFT_DRAW_DrawGilroyText(uint16_t x,
                                           uint16_t y,
                                           const char* text,
                                           uint16_t font_size,
                                           uint16_t bg_color,
                                           uint16_t text_color);

/**
 * @brief   Draw a centered single-line Gilroy text string and return its clipped rectangle.
 * @param   center_x    Desired text rectangle center x.
 * @param   top_y       Desired text rectangle top y.
 * @param   rect_x0     Returned clipped rectangle left coordinate.
 * @param   rect_y0     Returned clipped rectangle top coordinate.
 * @param   rect_x1     Returned clipped rectangle right coordinate.
 * @param   rect_y1     Returned clipped rectangle bottom coordinate.
 * @param   text        UTF-8 text string.
 * @param   font_size   Requested font size in pixels.
 * @param   bg_color    Rectangle background RGB565 color.
 * @param   text_color  Character foreground RGB565 color.
 * @return  1 on complete success, otherwise 0.
 * @note    The function keeps the rectangle inside the logical TFT area and draws only the first text line.
 */
extern uint8_t SSP_TFT_DRAW_DrawGilroyTextCenterTop(uint16_t center_x,
                                                    uint16_t top_y,
                                                    uint16_t* rect_x0,
                                                    uint16_t* rect_y0,
                                                    uint16_t* rect_x1,
                                                    uint16_t* rect_y1,
                                                    const char* text,
                                                    uint16_t font_size,
                                                    uint16_t bg_color,
                                                    uint16_t text_color);

/**
 * @brief   Generate and draw a 120x120 QRCode.
 * @param   x     QRCode area left coordinate.
 * @param   y     QRCode area top coordinate.
 * @param   text  QRCode text payload.
 * @return  1 on success, otherwise 0.
 */
extern uint8_t SSP_TFT_DRAW_DrawQRCode(uint16_t x, uint16_t y, const char* text);

/**
 * @brief   Draw a progress ring.
 * @param   x               Ring center x.
 * @param   y               Ring center y.
 * @param   inner_radius    Inner radius in pixels.
 * @param   outer_radius    Outer radius in pixels.
 * @param   percent         Active percent, 0 to 100.
 * @param   active_color    Active arc RGB565 color.
 * @param   inactive_color  Inactive ring RGB565 color.
 * @note    Uses SSP_TFT_DRAW_RING_DEFAULT_BG_COLOR as the opaque background for anti-aliased edge pixels.
 */
extern void SSP_TFT_DRAW_DrawRing(uint16_t x,
                                  uint16_t y,
                                  uint16_t inner_radius,
                                  uint16_t outer_radius,
                                  uint8_t percent,
                                  uint16_t active_color,
                                  uint16_t inactive_color);

/**
 * @brief   Draw an anti-aliased progress ring on an opaque background.
 * @param   x               Ring center x.
 * @param   y               Ring center y.
 * @param   inner_radius    Inner radius in pixels.
 * @param   outer_radius    Outer radius in pixels.
 * @param   percent         Active percent, 0 to 100.
 * @param   active_color    Active arc RGB565 color.
 * @param   inactive_color  Inactive ring RGB565 color.
 * @param   bg_color        Background RGB565 color used for edge blending and the ring bounding box.
 */
extern void SSP_TFT_DRAW_DrawRingAA(uint16_t x,
                                    uint16_t y,
                                    uint16_t inner_radius,
                                    uint16_t outer_radius,
                                    uint8_t percent,
                                    uint16_t active_color,
                                    uint16_t inactive_color,
                                    uint16_t bg_color);

/**
 * @brief   Update only changed ring arc pixels between two percents.
 * @param   x               Ring center x.
 * @param   y               Ring center y.
 * @param   inner_radius    Inner radius in pixels.
 * @param   outer_radius    Outer radius in pixels.
 * @param   old_percent     Current on-screen active percent, 0 to 100.
 * @param   new_percent     Target active percent, 0 to 100.
 * @param   active_color    Active arc RGB565 color.
 * @param   inactive_color  Inactive ring RGB565 color.
 * @note    Uses SSP_TFT_DRAW_RING_DEFAULT_BG_COLOR as the opaque background for anti-aliased edge pixels.
 */
extern void SSP_TFT_DRAW_UpdateRingPercent(uint16_t x,
                                           uint16_t y,
                                           uint16_t inner_radius,
                                           uint16_t outer_radius,
                                           uint8_t old_percent,
                                           uint8_t new_percent,
                                           uint16_t active_color,
                                           uint16_t inactive_color);

/**
 * @brief   Update only changed anti-aliased ring arc pixels between two percents.
 * @param   x               Ring center x.
 * @param   y               Ring center y.
 * @param   inner_radius    Inner radius in pixels.
 * @param   outer_radius    Outer radius in pixels.
 * @param   old_percent     Current on-screen active percent, 0 to 100.
 * @param   new_percent     Target active percent, 0 to 100.
 * @param   active_color    Active arc RGB565 color.
 * @param   inactive_color  Inactive ring RGB565 color.
 * @param   bg_color        Background RGB565 color used for edge blending.
 * @note    The first ring must already be drawn with the same geometry and colors.
 */
extern void SSP_TFT_DRAW_UpdateRingPercentAA(uint16_t x,
                                             uint16_t y,
                                             uint16_t inner_radius,
                                             uint16_t outer_radius,
                                             uint8_t old_percent,
                                             uint8_t new_percent,
                                             uint16_t active_color,
                                             uint16_t inactive_color,
                                             uint16_t bg_color);

#endif
#endif
