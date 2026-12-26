/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            SSP_TFT_DRAW.c
 * @brief           TFT drawing service.
 * @details         Keeps controller-specific bus operations inside the selected TFT BSP and implements drawing
 *                  primitives, image rendering, QRCode, ring and scalable bitmap-font rendering here.
 * @author          Codex
 * @version         V1.00
 * @date            2026-05-20
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#include "ProjectConfig.h"
#include "SSP_TFT_DRAW.h"
#include "SSP_TFT_DRAW_FONT.h"
#include "QRCode/qrcode.h"

#undef DBG_LEVEL
#undef DBG_SECTION_NAME
#define DBG_LEVEL DBG_DEBUG
#define DBG_SECTION_NAME "TFT_DRAW"
#include <rtdbg.h>

#ifdef SSP_USED_MODULE_TFT_DRAW

#ifdef LOG
#define SSP_TFT_DRAW_LOG LOG
#else
#define SSP_TFT_DRAW_LOG LOG_RAW
#endif

#ifdef BSP_USED_MODULE_ST7735S
#define SSP_TFT_DRAW_BSP_IS_READY()             BSP_ST7735S_IsReady()
#define SSP_TFT_DRAW_BSP_SET_WINDOW             BSP_ST7735S_SetWindow
#define SSP_TFT_DRAW_BSP_WRITE_DATA             BSP_ST7735S_WriteData
#define SSP_TFT_DRAW_BSP_WRITE_DATA_BUFFER      BSP_ST7735S_WriteDataBuffer
#define SSP_TFT_DRAW_BSP_WRITE_COLOR_REPEAT     BSP_ST7735S_WriteColorRepeat
#define SSP_TFT_DRAW_BSP_WIDTH                  BSP_ST7735S_WIDTH
#define SSP_TFT_DRAW_BSP_HEIGHT                 BSP_ST7735S_HEIGHT
#else
#error "SSP_TFT_DRAW requires BSP_USED_MODULE_ST7735S"
#endif

#define SSP_TFT_DRAW_QRCODE_VERSION      (8u)
#define SSP_TFT_DRAW_QRCODE_ECC          (ECC_LOW)
#define SSP_TFT_DRAW_QRCODE_PIXEL_SIZE   (120u)
#define SSP_TFT_DRAW_QRCODE_MARGIN_LEFT  (5u)
#define SSP_TFT_DRAW_QRCODE_MARGIN_TOP   (5u)
#define SSP_TFT_DRAW_QRCODE_SCALE        (2u)
#define SSP_TFT_DRAW_QRCODE_MARGIN_LEFT_PIXELS  (SSP_TFT_DRAW_QRCODE_MARGIN_LEFT * SSP_TFT_DRAW_QRCODE_SCALE)
#define SSP_TFT_DRAW_QRCODE_MARGIN_TOP_PIXELS   (SSP_TFT_DRAW_QRCODE_MARGIN_TOP * SSP_TFT_DRAW_QRCODE_SCALE)
#define SSP_TFT_DRAW_QRCODE_MODULE_SIZE  ((SSP_TFT_DRAW_QRCODE_VERSION * 4u) + 17u)
#define SSP_TFT_DRAW_QRCODE_BUFFER_SIZE  (((SSP_TFT_DRAW_QRCODE_MODULE_SIZE * SSP_TFT_DRAW_QRCODE_MODULE_SIZE) + 7u) / 8u)
#define SSP_TFT_DRAW_RING_AA_SCALE       (4)
#define SSP_TFT_DRAW_RING_AA_CENTER      (2)
#define SSP_TFT_DRAW_RING_AA_SAMPLE_MAX  (4u)
#define SSP_TFT_DRAW_FONT_AA_SAMPLE_MAX  (16u)
#define SSP_TFT_DRAW_FONT_COVERAGE_MAX   (3u)
#define SSP_TFT_DRAW_RING_TRIG_SCALE     (1024)
#define SSP_TFT_DRAW_RING_CLIP_MARGIN    (2)

#ifndef SSP_TFT_DRAW_RING_DEFAULT_BG_COLOR
#define SSP_TFT_DRAW_RING_DEFAULT_BG_COLOR SSP_TFT_DRAW_COLOR_BLACK
#endif

#ifndef SSP_TFT_DRAW_RING_PERF_LOG_ENABLE
#define SSP_TFT_DRAW_RING_PERF_LOG_ENABLE (1u)
#endif

#ifndef SSP_TFT_DRAW_SOFTWARE_ROTATE_CW
#define SSP_TFT_DRAW_SOFTWARE_ROTATE_CW (0u)
#endif

#if (SSP_TFT_DRAW_SOFTWARE_ROTATE_CW != 0u)
#define SSP_TFT_DRAW_LOGICAL_WIDTH  SSP_TFT_DRAW_BSP_HEIGHT
#define SSP_TFT_DRAW_LOGICAL_HEIGHT SSP_TFT_DRAW_BSP_WIDTH
#else
#define SSP_TFT_DRAW_LOGICAL_WIDTH  SSP_TFT_DRAW_BSP_WIDTH
#define SSP_TFT_DRAW_LOGICAL_HEIGHT SSP_TFT_DRAW_BSP_HEIGHT
#endif

#define SSP_TFT_DRAW_MAX_VALUE(a, b) (((a) > (b)) ? (a) : (b))
#define SSP_TFT_DRAW_LINE_PIXEL_COUNT \
    SSP_TFT_DRAW_MAX_VALUE(SSP_TFT_DRAW_QRCODE_PIXEL_SIZE, \
                           SSP_TFT_DRAW_MAX_VALUE(SSP_TFT_DRAW_BSP_WIDTH, SSP_TFT_DRAW_LOGICAL_WIDTH))
#define SSP_TFT_DRAW_LINE_BYTES (SSP_TFT_DRAW_LINE_PIXEL_COUNT * 2u)

static uint8_t gsSSPTFTDrawQRCodeBuffer[SSP_TFT_DRAW_QRCODE_BUFFER_SIZE];
static uint8_t gsSSPTFTDrawLineBuffer[SSP_TFT_DRAW_LINE_BYTES];

/**
 * @brief   Cached active-arc context used by ring rendering.
 */
typedef struct
{
    uint8_t Percent;
    uint16_t ActiveAngle;
    int32_t VectorX;
    int32_t VectorY;
} tSSPTFTDrawRingArcContext_t;

#if ((BSP_ST7735S_MADCTL & BSP_ST7735S_MADCTL_BGR) != 0u)
#define SSP_TFT_DRAW_RGB888_TO_PANEL565(red, green, blue) \
    ((uint16_t)(((((uint16_t)(blue)) & 0xF8u) << 8) | ((((uint16_t)(green)) & 0xFCu) << 3) | (((uint16_t)(red)) >> 3)))
#else
#define SSP_TFT_DRAW_RGB888_TO_PANEL565(red, green, blue) \
    ((uint16_t)(((((uint16_t)(red)) & 0xF8u) << 8) | ((((uint16_t)(green)) & 0xFCu) << 3) | (((uint16_t)(blue)) >> 3)))
#endif

/**
 * @brief   Standard red 4bpp map. Index 0 is unused by the map and supplied by the caller.
 */
static const uint16_t gsSSPTFTDrawImageMapRED[16] =
{
    SSP_TFT_DRAW_RGB888_TO_PANEL565(  0u,   0u,   0u), SSP_TFT_DRAW_RGB888_TO_PANEL565(255u, 255u, 255u), SSP_TFT_DRAW_RGB888_TO_PANEL565(255u, 219u, 219u), SSP_TFT_DRAW_RGB888_TO_PANEL565(255u, 182u, 182u),
    SSP_TFT_DRAW_RGB888_TO_PANEL565(255u, 146u, 146u), SSP_TFT_DRAW_RGB888_TO_PANEL565(255u, 109u, 109u), SSP_TFT_DRAW_RGB888_TO_PANEL565(255u,  73u,  73u), SSP_TFT_DRAW_RGB888_TO_PANEL565(255u,  36u,  36u),
    SSP_TFT_DRAW_RGB888_TO_PANEL565(255u,   0u,   0u), SSP_TFT_DRAW_RGB888_TO_PANEL565(228u,   0u,   0u), SSP_TFT_DRAW_RGB888_TO_PANEL565(200u,   0u,   0u), SSP_TFT_DRAW_RGB888_TO_PANEL565(173u,   0u,   0u),
    SSP_TFT_DRAW_RGB888_TO_PANEL565(146u,   0u,   0u), SSP_TFT_DRAW_RGB888_TO_PANEL565(118u,   0u,   0u), SSP_TFT_DRAW_RGB888_TO_PANEL565( 91u,   0u,   0u), SSP_TFT_DRAW_RGB888_TO_PANEL565( 64u,   0u,   0u),
};

static const uint16_t gsSSPTFTDrawImageMapGREEN[16] =
{
    SSP_TFT_DRAW_RGB888_TO_PANEL565(  0u,   0u,   0u), SSP_TFT_DRAW_RGB888_TO_PANEL565(255u, 255u, 255u), SSP_TFT_DRAW_RGB888_TO_PANEL565(219u, 255u, 219u), SSP_TFT_DRAW_RGB888_TO_PANEL565(182u, 255u, 182u),
    SSP_TFT_DRAW_RGB888_TO_PANEL565(146u, 255u, 146u), SSP_TFT_DRAW_RGB888_TO_PANEL565(109u, 255u, 109u), SSP_TFT_DRAW_RGB888_TO_PANEL565( 73u, 255u,  73u), SSP_TFT_DRAW_RGB888_TO_PANEL565( 36u, 255u,  36u),
    SSP_TFT_DRAW_RGB888_TO_PANEL565(  0u, 255u,   0u), SSP_TFT_DRAW_RGB888_TO_PANEL565(  0u, 228u,   0u), SSP_TFT_DRAW_RGB888_TO_PANEL565(  0u, 200u,   0u), SSP_TFT_DRAW_RGB888_TO_PANEL565(  0u, 173u,   0u),
    SSP_TFT_DRAW_RGB888_TO_PANEL565(  0u, 146u,   0u), SSP_TFT_DRAW_RGB888_TO_PANEL565(  0u, 118u,   0u), SSP_TFT_DRAW_RGB888_TO_PANEL565(  0u,  91u,   0u), SSP_TFT_DRAW_RGB888_TO_PANEL565(  0u,  64u,   0u),
};

static const uint16_t gsSSPTFTDrawImageMapBLUE[16] =
{
    SSP_TFT_DRAW_RGB888_TO_PANEL565(  0u,   0u,   0u), SSP_TFT_DRAW_RGB888_TO_PANEL565(255u, 255u, 255u), SSP_TFT_DRAW_RGB888_TO_PANEL565(219u, 219u, 255u), SSP_TFT_DRAW_RGB888_TO_PANEL565(182u, 182u, 255u),
    SSP_TFT_DRAW_RGB888_TO_PANEL565(146u, 146u, 255u), SSP_TFT_DRAW_RGB888_TO_PANEL565(109u, 109u, 255u), SSP_TFT_DRAW_RGB888_TO_PANEL565( 73u,  73u, 255u), SSP_TFT_DRAW_RGB888_TO_PANEL565( 36u,  36u, 255u),
    SSP_TFT_DRAW_RGB888_TO_PANEL565(  0u,   0u, 255u), SSP_TFT_DRAW_RGB888_TO_PANEL565(  0u,   0u, 228u), SSP_TFT_DRAW_RGB888_TO_PANEL565(  0u,   0u, 200u), SSP_TFT_DRAW_RGB888_TO_PANEL565(  0u,   0u, 173u),
    SSP_TFT_DRAW_RGB888_TO_PANEL565(  0u,   0u, 146u), SSP_TFT_DRAW_RGB888_TO_PANEL565(  0u,   0u, 118u), SSP_TFT_DRAW_RGB888_TO_PANEL565(  0u,   0u,  91u), SSP_TFT_DRAW_RGB888_TO_PANEL565(  0u,   0u,  64u),
};

static const uint16_t gsSSPTFTDrawImageMapYELLOW[16] =
{
    SSP_TFT_DRAW_RGB888_TO_PANEL565(  0u,   0u,   0u), SSP_TFT_DRAW_RGB888_TO_PANEL565(255u, 255u, 255u), SSP_TFT_DRAW_RGB888_TO_PANEL565(255u, 250u, 219u), SSP_TFT_DRAW_RGB888_TO_PANEL565(255u, 245u, 182u),
    SSP_TFT_DRAW_RGB888_TO_PANEL565(255u, 240u, 146u), SSP_TFT_DRAW_RGB888_TO_PANEL565(255u, 235u, 109u), SSP_TFT_DRAW_RGB888_TO_PANEL565(255u, 230u,  73u), SSP_TFT_DRAW_RGB888_TO_PANEL565(255u, 225u,  36u),
    SSP_TFT_DRAW_RGB888_TO_PANEL565(255u, 220u,   0u), SSP_TFT_DRAW_RGB888_TO_PANEL565(228u, 196u,   0u), SSP_TFT_DRAW_RGB888_TO_PANEL565(200u, 173u,   0u), SSP_TFT_DRAW_RGB888_TO_PANEL565(173u, 149u,   0u),
    SSP_TFT_DRAW_RGB888_TO_PANEL565(146u, 126u,   0u), SSP_TFT_DRAW_RGB888_TO_PANEL565(118u, 102u,   0u), SSP_TFT_DRAW_RGB888_TO_PANEL565( 91u,  79u,   0u), SSP_TFT_DRAW_RGB888_TO_PANEL565( 64u,  55u,   0u),
};

static const uint16_t gsSSPTFTDrawImageMapORANGE[16] =
{
    SSP_TFT_DRAW_RGB888_TO_PANEL565(  0u,   0u,   0u), SSP_TFT_DRAW_RGB888_TO_PANEL565(255u, 255u, 255u), SSP_TFT_DRAW_RGB888_TO_PANEL565(255u, 237u, 219u), SSP_TFT_DRAW_RGB888_TO_PANEL565(255u, 219u, 182u),
    SSP_TFT_DRAW_RGB888_TO_PANEL565(255u, 201u, 146u), SSP_TFT_DRAW_RGB888_TO_PANEL565(255u, 182u, 109u), SSP_TFT_DRAW_RGB888_TO_PANEL565(255u, 164u,  73u), SSP_TFT_DRAW_RGB888_TO_PANEL565(255u, 146u,  36u),
    SSP_TFT_DRAW_RGB888_TO_PANEL565(255u, 128u,   0u), SSP_TFT_DRAW_RGB888_TO_PANEL565(228u, 114u,   0u), SSP_TFT_DRAW_RGB888_TO_PANEL565(200u, 101u,   0u), SSP_TFT_DRAW_RGB888_TO_PANEL565(173u,  87u,   0u),
    SSP_TFT_DRAW_RGB888_TO_PANEL565(146u,  73u,   0u), SSP_TFT_DRAW_RGB888_TO_PANEL565(118u,  59u,   0u), SSP_TFT_DRAW_RGB888_TO_PANEL565( 91u,  46u,   0u), SSP_TFT_DRAW_RGB888_TO_PANEL565( 64u,  32u,   0u),
};

static const uint16_t gsSSPTFTDrawImageMapCYAN[16] =
{
    SSP_TFT_DRAW_RGB888_TO_PANEL565(  0u,   0u,   0u), SSP_TFT_DRAW_RGB888_TO_PANEL565(255u, 255u, 255u), SSP_TFT_DRAW_RGB888_TO_PANEL565(219u, 255u, 255u), SSP_TFT_DRAW_RGB888_TO_PANEL565(182u, 255u, 255u),
    SSP_TFT_DRAW_RGB888_TO_PANEL565(146u, 255u, 255u), SSP_TFT_DRAW_RGB888_TO_PANEL565(109u, 255u, 255u), SSP_TFT_DRAW_RGB888_TO_PANEL565( 73u, 255u, 255u), SSP_TFT_DRAW_RGB888_TO_PANEL565( 36u, 255u, 255u),
    SSP_TFT_DRAW_RGB888_TO_PANEL565(  0u, 255u, 255u), SSP_TFT_DRAW_RGB888_TO_PANEL565(  0u, 228u, 228u), SSP_TFT_DRAW_RGB888_TO_PANEL565(  0u, 200u, 200u), SSP_TFT_DRAW_RGB888_TO_PANEL565(  0u, 173u, 173u),
    SSP_TFT_DRAW_RGB888_TO_PANEL565(  0u, 146u, 146u), SSP_TFT_DRAW_RGB888_TO_PANEL565(  0u, 118u, 118u), SSP_TFT_DRAW_RGB888_TO_PANEL565(  0u,  91u,  91u), SSP_TFT_DRAW_RGB888_TO_PANEL565(  0u,  64u,  64u),
};

static const uint16_t gsSSPTFTDrawImageMapMAGENTA[16] =
{
    SSP_TFT_DRAW_RGB888_TO_PANEL565(  0u,   0u,   0u), SSP_TFT_DRAW_RGB888_TO_PANEL565(255u, 255u, 255u), SSP_TFT_DRAW_RGB888_TO_PANEL565(255u, 219u, 255u), SSP_TFT_DRAW_RGB888_TO_PANEL565(255u, 182u, 255u),
    SSP_TFT_DRAW_RGB888_TO_PANEL565(255u, 146u, 255u), SSP_TFT_DRAW_RGB888_TO_PANEL565(255u, 109u, 255u), SSP_TFT_DRAW_RGB888_TO_PANEL565(255u,  73u, 255u), SSP_TFT_DRAW_RGB888_TO_PANEL565(255u,  36u, 255u),
    SSP_TFT_DRAW_RGB888_TO_PANEL565(255u,   0u, 255u), SSP_TFT_DRAW_RGB888_TO_PANEL565(228u,   0u, 228u), SSP_TFT_DRAW_RGB888_TO_PANEL565(200u,   0u, 200u), SSP_TFT_DRAW_RGB888_TO_PANEL565(173u,   0u, 173u),
    SSP_TFT_DRAW_RGB888_TO_PANEL565(146u,   0u, 146u), SSP_TFT_DRAW_RGB888_TO_PANEL565(118u,   0u, 118u), SSP_TFT_DRAW_RGB888_TO_PANEL565( 91u,   0u,  91u), SSP_TFT_DRAW_RGB888_TO_PANEL565( 64u,   0u,  64u),
};

static const uint16_t gsSSPTFTDrawImageMapWHITE[16] =
{
    SSP_TFT_DRAW_RGB888_TO_PANEL565(  0u,   0u,   0u), SSP_TFT_DRAW_RGB888_TO_PANEL565(255u, 255u, 255u), SSP_TFT_DRAW_RGB888_TO_PANEL565(246u, 246u, 246u), SSP_TFT_DRAW_RGB888_TO_PANEL565(237u, 237u, 237u),
    SSP_TFT_DRAW_RGB888_TO_PANEL565(228u, 228u, 228u), SSP_TFT_DRAW_RGB888_TO_PANEL565(219u, 219u, 219u), SSP_TFT_DRAW_RGB888_TO_PANEL565(210u, 210u, 210u), SSP_TFT_DRAW_RGB888_TO_PANEL565(201u, 201u, 201u),
    SSP_TFT_DRAW_RGB888_TO_PANEL565(192u, 192u, 192u), SSP_TFT_DRAW_RGB888_TO_PANEL565(182u, 182u, 182u), SSP_TFT_DRAW_RGB888_TO_PANEL565(173u, 173u, 173u), SSP_TFT_DRAW_RGB888_TO_PANEL565(164u, 164u, 164u),
    SSP_TFT_DRAW_RGB888_TO_PANEL565(155u, 155u, 155u), SSP_TFT_DRAW_RGB888_TO_PANEL565(146u, 146u, 146u), SSP_TFT_DRAW_RGB888_TO_PANEL565(137u, 137u, 137u), SSP_TFT_DRAW_RGB888_TO_PANEL565(128u, 128u, 128u),
};

static const uint16_t gsSSPTFTDrawImageMapGRAY[16] =
{
    SSP_TFT_DRAW_RGB888_TO_PANEL565(  0u,   0u,   0u), SSP_TFT_DRAW_RGB888_TO_PANEL565(238u, 238u, 238u), SSP_TFT_DRAW_RGB888_TO_PANEL565(224u, 224u, 224u), SSP_TFT_DRAW_RGB888_TO_PANEL565(211u, 211u, 211u),
    SSP_TFT_DRAW_RGB888_TO_PANEL565(197u, 197u, 197u), SSP_TFT_DRAW_RGB888_TO_PANEL565(184u, 184u, 184u), SSP_TFT_DRAW_RGB888_TO_PANEL565(170u, 170u, 170u), SSP_TFT_DRAW_RGB888_TO_PANEL565(157u, 157u, 157u),
    SSP_TFT_DRAW_RGB888_TO_PANEL565(143u, 143u, 143u), SSP_TFT_DRAW_RGB888_TO_PANEL565(129u, 129u, 129u), SSP_TFT_DRAW_RGB888_TO_PANEL565(116u, 116u, 116u), SSP_TFT_DRAW_RGB888_TO_PANEL565(102u, 102u, 102u),
    SSP_TFT_DRAW_RGB888_TO_PANEL565( 89u,  89u,  89u), SSP_TFT_DRAW_RGB888_TO_PANEL565( 75u,  75u,  75u), SSP_TFT_DRAW_RGB888_TO_PANEL565( 62u,  62u,  62u), SSP_TFT_DRAW_RGB888_TO_PANEL565( 48u,  48u,  48u),
};

static const uint16_t gsSSPTFTDrawImageMapBLACK[16] =
{
    SSP_TFT_DRAW_RGB888_TO_PANEL565(  0u,   0u,   0u), SSP_TFT_DRAW_RGB888_TO_PANEL565(224u, 224u, 224u), SSP_TFT_DRAW_RGB888_TO_PANEL565(208u, 208u, 208u), SSP_TFT_DRAW_RGB888_TO_PANEL565(192u, 192u, 192u),
    SSP_TFT_DRAW_RGB888_TO_PANEL565(176u, 176u, 176u), SSP_TFT_DRAW_RGB888_TO_PANEL565(160u, 160u, 160u), SSP_TFT_DRAW_RGB888_TO_PANEL565(144u, 144u, 144u), SSP_TFT_DRAW_RGB888_TO_PANEL565(128u, 128u, 128u),
    SSP_TFT_DRAW_RGB888_TO_PANEL565(112u, 112u, 112u), SSP_TFT_DRAW_RGB888_TO_PANEL565( 96u,  96u,  96u), SSP_TFT_DRAW_RGB888_TO_PANEL565( 80u,  80u,  80u), SSP_TFT_DRAW_RGB888_TO_PANEL565( 64u,  64u,  64u),
    SSP_TFT_DRAW_RGB888_TO_PANEL565( 48u,  48u,  48u), SSP_TFT_DRAW_RGB888_TO_PANEL565( 32u,  32u,  32u), SSP_TFT_DRAW_RGB888_TO_PANEL565( 16u,  16u,  16u), SSP_TFT_DRAW_RGB888_TO_PANEL565(  0u,   0u,   0u),
};

/**
 * @brief   Sine lookup table for 0 to 90 degrees, scaled by 1024.
 */
static const int16_t gsSSPTFTDrawSin90Table[] =
{
    0, 18, 36, 54, 71, 89, 107, 125, 143, 160, 178, 195, 213,
    230, 248, 265, 282, 299, 316, 333, 350, 367, 384, 400, 416, 433,
    449, 465, 481, 496, 512, 527, 543, 558, 573, 587, 602, 616, 630,
    644, 658, 672, 685, 698, 711, 724, 737, 749, 761, 773, 784, 796,
    807, 818, 828, 839, 849, 859, 868, 878, 887, 896, 904, 912, 920,
    928, 935, 943, 949, 956, 962, 968, 974, 979, 984, 989, 994, 998,
    1002, 1005, 1008, 1011, 1014, 1016, 1018, 1020, 1022, 1023, 1023, 1024, 1024
};

/**
 * @brief   Fill one clipped physical LCD area.
 * @param   x0     Physical area start x.
 * @param   y0     Physical area start y.
 * @param   x1     Physical area end x.
 * @param   y1     Physical area end y.
 * @param   color  RGB565 color.
 */
void SSP_TFT_DRAW_FillPhysicalArea(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color)
{
    uint16_t phys_x0;
    uint16_t phys_x1;
    uint16_t phys_y0;
    uint16_t phys_y1;
    uint16_t draw_width;
    uint16_t draw_height;
    uint32_t pixel_count;

    if (SSP_TFT_DRAW_BSP_IS_READY() == 0u)
    {
        return;
    }

    if ((x0 > x1) || (y0 > y1))
    {
        return;
    }

    if ((x1 < 0) || (y1 < 0) || (x0 >= (int16_t)SSP_TFT_DRAW_BSP_WIDTH) || (y0 >= (int16_t)SSP_TFT_DRAW_BSP_HEIGHT))
    {
        return;
    }

    if (x0 < 0)
    {
        x0 = 0;
    }
    if (y0 < 0)
    {
        y0 = 0;
    }
    if (x1 >= (int16_t)SSP_TFT_DRAW_BSP_WIDTH)
    {
        x1 = (int16_t)SSP_TFT_DRAW_BSP_WIDTH - 1;
    }
    if (y1 >= (int16_t)SSP_TFT_DRAW_BSP_HEIGHT)
    {
        y1 = (int16_t)SSP_TFT_DRAW_BSP_HEIGHT - 1;
    }

    phys_x0 = (uint16_t)x0;
    phys_x1 = (uint16_t)x1;
    phys_y0 = (uint16_t)y0;
    phys_y1 = (uint16_t)y1;

    SSP_TFT_DRAW_BSP_SET_WINDOW(phys_x0, phys_y0, phys_x1, phys_y1);
    draw_width = (uint16_t)(phys_x1 - phys_x0 + 1u);
    draw_height = (uint16_t)(phys_y1 - phys_y0 + 1u);
    pixel_count = (uint32_t)draw_width * (uint32_t)draw_height;
    SSP_TFT_DRAW_BSP_WRITE_COLOR_REPEAT(color, pixel_count);
}

void SSP_TFT_DRAW_FillArea(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color)
{
    SSP_TFT_DRAW_FillPhysicalArea((int16_t)x0, (int16_t)y0, (int16_t)x1, (int16_t)y1, color);
}

void SSP_TFT_DRAW_FillColor(uint16_t color)
{
    SSP_TFT_DRAW_FillPhysicalArea(0,
                                  0,
                                  (int16_t)SSP_TFT_DRAW_BSP_WIDTH - 1,
                                  (int16_t)SSP_TFT_DRAW_BSP_HEIGHT - 1,
                                  color);
}

/**
 * @brief   Write one clipped logical horizontal run.
 * @param   x            Logical run start x.
 * @param   y            Logical run y.
 * @param   data         RGB565 big-endian pixel buffer.
 * @param   pixel_count  Pixel count in the run.
 * @note    When software rotation is enabled, the logical horizontal run is written as a physical vertical run.
 */
static void SSP_TFT_DRAW_WriteLogicalRun(int32_t x, int32_t y, const uint8_t* data, uint16_t pixel_count)
{
#if (SSP_TFT_DRAW_SOFTWARE_ROTATE_CW != 0u)
    int32_t physical_x;
    int32_t physical_y0;
    int32_t physical_y1;
#endif

    if ((pixel_count == 0u) || (data == NULL))
    {
        return;
    }

#if (SSP_TFT_DRAW_SOFTWARE_ROTATE_CW != 0u)
    physical_x = (int32_t)SSP_TFT_DRAW_LOGICAL_HEIGHT - 1 - y;
    physical_y0 = x;
    physical_y1 = x + (int32_t)pixel_count - 1;
    SSP_TFT_DRAW_BSP_SET_WINDOW((uint16_t)physical_x,
                                (uint16_t)physical_y0,
                                (uint16_t)physical_x,
                                (uint16_t)physical_y1);
#else
    SSP_TFT_DRAW_BSP_SET_WINDOW((uint16_t)x,
                                (uint16_t)y,
                                (uint16_t)(x + (int32_t)pixel_count - 1),
                                (uint16_t)y);
#endif
    SSP_TFT_DRAW_BSP_WRITE_DATA_BUFFER(data, (uint16_t)(pixel_count * 2u));
}

/**
 * @brief   Fill one logical area.
 * @param   x0     Logical area start x.
 * @param   y0     Logical area start y.
 * @param   x1     Logical area end x.
 * @param   y1     Logical area end y.
 * @param   color  RGB565 color.
 */
static void SSP_TFT_DRAW_FillLogicalArea(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t color)
{
#if (SSP_TFT_DRAW_SOFTWARE_ROTATE_CW != 0u)
    int32_t physical_x0;
    int32_t physical_x1;
    int32_t physical_y0;
    int32_t physical_y1;
#endif

    if ((x0 > x1) || (y0 > y1))
    {
        return;
    }

    if ((x1 < 0) ||
        (y1 < 0) ||
        (x0 >= (int32_t)SSP_TFT_DRAW_LOGICAL_WIDTH) ||
        (y0 >= (int32_t)SSP_TFT_DRAW_LOGICAL_HEIGHT))
    {
        return;
    }

    if (x0 < 0)
    {
        x0 = 0;
    }
    if (y0 < 0)
    {
        y0 = 0;
    }
    if (x1 >= (int32_t)SSP_TFT_DRAW_LOGICAL_WIDTH)
    {
        x1 = (int32_t)SSP_TFT_DRAW_LOGICAL_WIDTH - 1;
    }
    if (y1 >= (int32_t)SSP_TFT_DRAW_LOGICAL_HEIGHT)
    {
        y1 = (int32_t)SSP_TFT_DRAW_LOGICAL_HEIGHT - 1;
    }

#if (SSP_TFT_DRAW_SOFTWARE_ROTATE_CW != 0u)
    physical_x0 = (int32_t)SSP_TFT_DRAW_LOGICAL_HEIGHT - 1 - y1;
    physical_x1 = (int32_t)SSP_TFT_DRAW_LOGICAL_HEIGHT - 1 - y0;
    physical_y0 = x0;
    physical_y1 = x1;
    SSP_TFT_DRAW_FillPhysicalArea((int16_t)physical_x0,
                                  (int16_t)physical_y0,
                                  (int16_t)physical_x1,
                                  (int16_t)physical_y1,
                                  color);
#else
    SSP_TFT_DRAW_FillPhysicalArea((int16_t)x0, (int16_t)y0, (int16_t)x1, (int16_t)y1, color);
#endif
}

/**
 * @brief   Read one high-first 4bpp source pixel index.
 * @param   data          Packed source data.
 * @param   pixel_offset  Pixel offset from image origin.
 * @return  4-bit palette index.
 */
static uint8_t SSP_TFT_DRAW_ReadImage4BppPixel(const uint8_t* data, uint32_t pixel_offset)
{
    uint8_t packed;

    packed = data[pixel_offset >> 1];
    if ((pixel_offset & 0x01u) == 0u)
    {
        return (uint8_t)(packed >> 4);
    }

    return (uint8_t)(packed & 0x0Fu);
}

/**
 * @brief   Read one MSB-first 1bpp source pixel index.
 * @param   data          Packed source data.
 * @param   pixel_offset  Pixel offset from image origin.
 * @return  1-bit palette index.
 */
static uint8_t SSP_TFT_DRAW_ReadImage1BppPixel(const uint8_t* data, uint32_t pixel_offset)
{
    uint8_t packed;
    uint8_t mask;

    packed = data[pixel_offset >> 3];
    mask = (uint8_t)(0x80u >> (pixel_offset & 0x07u));

    return ((packed & mask) != 0u) ? 1u : 0u;
}

/**
 * @brief   Get one standard 4bpp icon color map.
 * @param   map_type  Standard map type.
 * @return  16-entry map; element 0 is ignored by the image renderer.
 */
static const uint16_t* SSP_TFT_DRAW_GetImage4BppMap(eSSPTFTDrawImage4BppMap_t map_type)
{
    switch (map_type)
    {
    case eSSP_TFT_DRAW_IMAGE_MAP_RED:
        return gsSSPTFTDrawImageMapRED;
    case eSSP_TFT_DRAW_IMAGE_MAP_GREEN:
        return gsSSPTFTDrawImageMapGREEN;
    case eSSP_TFT_DRAW_IMAGE_MAP_BLUE:
        return gsSSPTFTDrawImageMapBLUE;
    case eSSP_TFT_DRAW_IMAGE_MAP_YELLOW:
        return gsSSPTFTDrawImageMapYELLOW;
    case eSSP_TFT_DRAW_IMAGE_MAP_ORANGE:
        return gsSSPTFTDrawImageMapORANGE;
    case eSSP_TFT_DRAW_IMAGE_MAP_CYAN:
        return gsSSPTFTDrawImageMapCYAN;
    case eSSP_TFT_DRAW_IMAGE_MAP_MAGENTA:
        return gsSSPTFTDrawImageMapMAGENTA;
    case eSSP_TFT_DRAW_IMAGE_MAP_WHITE:
        return gsSSPTFTDrawImageMapWHITE;
    case eSSP_TFT_DRAW_IMAGE_MAP_BLACK:
        return gsSSPTFTDrawImageMapBLACK;
    case eSSP_TFT_DRAW_IMAGE_MAP_GRAY:
    default:
        return gsSSPTFTDrawImageMapGRAY;
    }
}

/**
 * @brief   Convert one 8bpp brightness index to a standard formula color.
 * @param   color_index  Brightness index, where 1 is lightest and 255 is darkest.
 * @param   map_type     Standard formula type.
 * @return  RGB565 panel color.
 */
static uint16_t SSP_TFT_DRAW_GetImage8BppColor(uint8_t color_index, eSSPTFTDrawImage8BppMap_t map_type)
{
    uint8_t main_channel;
    uint8_t side_channel;
    uint32_t scaled;

    if (color_index == 0u)
    {
        return SSP_TFT_DRAW_COLOR_BLACK;
    }

    if (color_index <= 128u)
    {
        main_channel = 255u;
        scaled = ((uint32_t)(color_index - 1u) * 255u) / 127u;
        side_channel = (uint8_t)(255u - scaled);
    }
    else
    {
        scaled = ((uint32_t)(color_index - 128u) * 191u) / 127u;
        main_channel = (uint8_t)(255u - scaled);
        side_channel = 0u;
    }

    switch (map_type)
    {
    case eSSP_TFT_DRAW_IMAGE_8BPP_MAP_GREEN:
        return SSP_TFT_DRAW_RGB888_TO_PANEL565(side_channel, main_channel, side_channel);
    case eSSP_TFT_DRAW_IMAGE_8BPP_MAP_RED:
    default:
        return SSP_TFT_DRAW_RGB888_TO_PANEL565(main_channel, side_channel, side_channel);
    }
}

uint8_t SSP_TFT_DRAW_DrawImage4BppWithMap(uint16_t x,
                                          uint16_t y,
                                          const tSSPTFTDrawImage4Bpp_t* image,
                                          uint16_t bg_color,
                                          const uint16_t color_map[16])
{
    int32_t area_x0;
    int32_t area_y0;
    int32_t area_x1;
    int32_t area_y1;
    int32_t draw_x0;
    int32_t draw_y0;
    int32_t draw_x1;
    int32_t draw_y1;
    int32_t row;
    uint32_t pixel_count;
    uint32_t expected_size;
    uint32_t pixel_offset;
    uint16_t draw_width;
    uint16_t col;
    uint8_t color_index;
    uint16_t color;

    if ((SSP_TFT_DRAW_BSP_IS_READY() == 0u) || (image == NULL) || (image->Data == NULL) || (color_map == NULL))
    {
        return 0u;
    }

    if ((image->Width == 0u) || (image->Height == 0u))
    {
        return 0u;
    }

    pixel_count = (uint32_t)image->Width * (uint32_t)image->Height;
    expected_size = (pixel_count + 1u) / 2u;
    if (image->DataSize < expected_size)
    {
        return 0u;
    }

    area_x0 = (int32_t)x;
    area_y0 = (int32_t)y;
    area_x1 = area_x0 + (int32_t)image->Width - 1;
    area_y1 = area_y0 + (int32_t)image->Height - 1;
    draw_x0 = area_x0;
    draw_y0 = area_y0;
    draw_x1 = area_x1;
    draw_y1 = area_y1;

    if ((draw_x1 < 0) ||
        (draw_y1 < 0) ||
        (draw_x0 >= (int32_t)SSP_TFT_DRAW_BSP_WIDTH) ||
        (draw_y0 >= (int32_t)SSP_TFT_DRAW_BSP_HEIGHT))
    {
        return 1u;
    }

    if (draw_x0 < 0)
    {
        draw_x0 = 0;
    }
    if (draw_y0 < 0)
    {
        draw_y0 = 0;
    }
    if (draw_x1 >= (int32_t)SSP_TFT_DRAW_BSP_WIDTH)
    {
        draw_x1 = (int32_t)SSP_TFT_DRAW_BSP_WIDTH - 1;
    }
    if (draw_y1 >= (int32_t)SSP_TFT_DRAW_BSP_HEIGHT)
    {
        draw_y1 = (int32_t)SSP_TFT_DRAW_BSP_HEIGHT - 1;
    }

    draw_width = (uint16_t)(draw_x1 - draw_x0 + 1);
    SSP_TFT_DRAW_BSP_SET_WINDOW((uint16_t)draw_x0, (uint16_t)draw_y0, (uint16_t)draw_x1, (uint16_t)draw_y1);

    for (row = draw_y0; row <= draw_y1; row++)
    {
        pixel_offset = ((uint32_t)(row - area_y0) * (uint32_t)image->Width) +
                       (uint32_t)(draw_x0 - area_x0);
        for (col = 0u; col < draw_width; col++)
        {
            color_index = SSP_TFT_DRAW_ReadImage4BppPixel(image->Data, pixel_offset + (uint32_t)col);
            color = (color_index == 0u) ? bg_color : color_map[color_index];
            gsSSPTFTDrawLineBuffer[(uint16_t)(col * 2u)] = (uint8_t)(color >> 8);
            gsSSPTFTDrawLineBuffer[(uint16_t)(col * 2u + 1u)] = (uint8_t)color;
        }

        SSP_TFT_DRAW_BSP_WRITE_DATA_BUFFER(gsSSPTFTDrawLineBuffer, (uint16_t)(draw_width * 2u));
    }

    return 1u;
}

uint8_t SSP_TFT_DRAW_DrawImage4Bpp(uint16_t x,
                                   uint16_t y,
                                   const tSSPTFTDrawImage4Bpp_t* image,
                                   uint16_t bg_color,
                                   eSSPTFTDrawImage4BppMap_t map_type)
{
    return SSP_TFT_DRAW_DrawImage4BppWithMap(x,
                                             y,
                                             image,
                                             bg_color,
                                             SSP_TFT_DRAW_GetImage4BppMap(map_type));
}

uint8_t SSP_TFT_DRAW_DrawImage8Bpp(uint16_t x,
                                   uint16_t y,
                                   const tSSPTFTDrawImage8Bpp_t* image,
                                   uint16_t bg_color,
                                   eSSPTFTDrawImage8BppMap_t map_type)
{
    int32_t area_x0;
    int32_t area_y0;
    int32_t area_x1;
    int32_t area_y1;
    int32_t draw_x0;
    int32_t draw_y0;
    int32_t draw_x1;
    int32_t draw_y1;
    int32_t row;
    uint32_t pixel_count;
    uint32_t pixel_offset;
    uint16_t draw_width;
    uint16_t col;
    uint8_t color_index;
    uint16_t color;

    if ((SSP_TFT_DRAW_BSP_IS_READY() == 0u) || (image == NULL) || (image->Data == NULL))
    {
        return 0u;
    }

    if ((image->Width == 0u) || (image->Height == 0u))
    {
        return 0u;
    }

    pixel_count = (uint32_t)image->Width * (uint32_t)image->Height;
    if (image->DataSize < pixel_count)
    {
        return 0u;
    }

    area_x0 = (int32_t)x;
    area_y0 = (int32_t)y;
    area_x1 = area_x0 + (int32_t)image->Width - 1;
    area_y1 = area_y0 + (int32_t)image->Height - 1;
    draw_x0 = area_x0;
    draw_y0 = area_y0;
    draw_x1 = area_x1;
    draw_y1 = area_y1;

    if ((draw_x1 < 0) ||
        (draw_y1 < 0) ||
        (draw_x0 >= (int32_t)SSP_TFT_DRAW_BSP_WIDTH) ||
        (draw_y0 >= (int32_t)SSP_TFT_DRAW_BSP_HEIGHT))
    {
        return 1u;
    }

    if (draw_x0 < 0)
    {
        draw_x0 = 0;
    }
    if (draw_y0 < 0)
    {
        draw_y0 = 0;
    }
    if (draw_x1 >= (int32_t)SSP_TFT_DRAW_BSP_WIDTH)
    {
        draw_x1 = (int32_t)SSP_TFT_DRAW_BSP_WIDTH - 1;
    }
    if (draw_y1 >= (int32_t)SSP_TFT_DRAW_BSP_HEIGHT)
    {
        draw_y1 = (int32_t)SSP_TFT_DRAW_BSP_HEIGHT - 1;
    }

    draw_width = (uint16_t)(draw_x1 - draw_x0 + 1);
    SSP_TFT_DRAW_BSP_SET_WINDOW((uint16_t)draw_x0, (uint16_t)draw_y0, (uint16_t)draw_x1, (uint16_t)draw_y1);

    for (row = draw_y0; row <= draw_y1; row++)
    {
        pixel_offset = ((uint32_t)(row - area_y0) * (uint32_t)image->Width) +
                       (uint32_t)(draw_x0 - area_x0);
        for (col = 0u; col < draw_width; col++)
        {
            color_index = image->Data[pixel_offset + (uint32_t)col];
            color = (color_index == 0u) ? bg_color : SSP_TFT_DRAW_GetImage8BppColor(color_index, map_type);
            gsSSPTFTDrawLineBuffer[(uint16_t)(col * 2u)] = (uint8_t)(color >> 8);
            gsSSPTFTDrawLineBuffer[(uint16_t)(col * 2u + 1u)] = (uint8_t)color;
        }

        SSP_TFT_DRAW_BSP_WRITE_DATA_BUFFER(gsSSPTFTDrawLineBuffer, (uint16_t)(draw_width * 2u));
    }

    return 1u;
}

uint8_t SSP_TFT_DRAW_DrawImage1Bpp(uint16_t x,
                                   uint16_t y,
                                   const tSSPTFTDrawImage1Bpp_t* image,
                                   uint16_t bg_color,
                                   uint16_t fg_color)
{
    int32_t area_x0;
    int32_t area_y0;
    int32_t area_x1;
    int32_t area_y1;
    int32_t draw_x0;
    int32_t draw_y0;
    int32_t draw_x1;
    int32_t draw_y1;
    int32_t row;
    uint32_t pixel_count;
    uint32_t expected_size;
    uint32_t pixel_offset;
    uint16_t draw_width;
    uint16_t col;
    uint8_t color_index;
    uint16_t color;

    if ((SSP_TFT_DRAW_BSP_IS_READY() == 0u) || (image == NULL) || (image->Data == NULL))
    {
        return 0u;
    }

    if ((image->Width == 0u) || (image->Height == 0u))
    {
        return 0u;
    }

    pixel_count = (uint32_t)image->Width * (uint32_t)image->Height;
    expected_size = (pixel_count + 7u) / 8u;
    if (image->DataSize < expected_size)
    {
        return 0u;
    }

    area_x0 = (int32_t)x;
    area_y0 = (int32_t)y;
    area_x1 = area_x0 + (int32_t)image->Width - 1;
    area_y1 = area_y0 + (int32_t)image->Height - 1;
    draw_x0 = area_x0;
    draw_y0 = area_y0;
    draw_x1 = area_x1;
    draw_y1 = area_y1;

    if ((draw_x1 < 0) ||
        (draw_y1 < 0) ||
        (draw_x0 >= (int32_t)SSP_TFT_DRAW_BSP_WIDTH) ||
        (draw_y0 >= (int32_t)SSP_TFT_DRAW_BSP_HEIGHT))
    {
        return 1u;
    }

    if (draw_x0 < 0)
    {
        draw_x0 = 0;
    }
    if (draw_y0 < 0)
    {
        draw_y0 = 0;
    }
    if (draw_x1 >= (int32_t)SSP_TFT_DRAW_BSP_WIDTH)
    {
        draw_x1 = (int32_t)SSP_TFT_DRAW_BSP_WIDTH - 1;
    }
    if (draw_y1 >= (int32_t)SSP_TFT_DRAW_BSP_HEIGHT)
    {
        draw_y1 = (int32_t)SSP_TFT_DRAW_BSP_HEIGHT - 1;
    }

    draw_width = (uint16_t)(draw_x1 - draw_x0 + 1);
    SSP_TFT_DRAW_BSP_SET_WINDOW((uint16_t)draw_x0, (uint16_t)draw_y0, (uint16_t)draw_x1, (uint16_t)draw_y1);

    for (row = draw_y0; row <= draw_y1; row++)
    {
        pixel_offset = ((uint32_t)(row - area_y0) * (uint32_t)image->Width) +
                       (uint32_t)(draw_x0 - area_x0);
        for (col = 0u; col < draw_width; col++)
        {
            color_index = SSP_TFT_DRAW_ReadImage1BppPixel(image->Data, pixel_offset + (uint32_t)col);
            color = (color_index == 0u) ? bg_color : fg_color;
            gsSSPTFTDrawLineBuffer[(uint16_t)(col * 2u)] = (uint8_t)(color >> 8);
            gsSSPTFTDrawLineBuffer[(uint16_t)(col * 2u + 1u)] = (uint8_t)color;
        }

        SSP_TFT_DRAW_BSP_WRITE_DATA_BUFFER(gsSSPTFTDrawLineBuffer, (uint16_t)(draw_width * 2u));
    }

    return 1u;
}

/**
 * @brief   Scale one font metric with ceiling rounding.
 * @param   value      Base-font metric.
 * @param   font_size  Requested font size.
 * @param   base_size  Base font size.
 * @return  Scaled metric, never zero when value is non-zero.
 */
static uint16_t SSP_TFT_DRAW_ScaleFontMetric(uint8_t value, uint16_t font_size, uint8_t base_size)
{
    uint32_t scaled;

    if ((value == 0u) || (font_size == 0u) || (base_size == 0u))
    {
        return 0u;
    }

    scaled = (uint32_t)value * (uint32_t)font_size;
    scaled = (scaled + (uint32_t)base_size - 1u) / (uint32_t)base_size;
    if (scaled == 0u)
    {
        scaled = 1u;
    }
    if (scaled > 0xFFFFu)
    {
        scaled = 0xFFFFu;
    }

    return (uint16_t)scaled;
}

/**
 * @brief   Scale one signed font offset with ceiling magnitude rounding.
 * @param   value      Base-font signed offset.
 * @param   font_size  Requested font size.
 * @param   base_size  Base font size.
 * @return  Scaled signed offset.
 */
static int16_t SSP_TFT_DRAW_ScaleFontOffset(int8_t value, uint16_t font_size, uint8_t base_size)
{
    if (value < 0)
    {
        return (int16_t)(-((int16_t)SSP_TFT_DRAW_ScaleFontMetric((uint8_t)(-value), font_size, base_size)));
    }

    return (int16_t)SSP_TFT_DRAW_ScaleFontMetric((uint8_t)value, font_size, base_size);
}

/**
 * @brief   Decode one UTF-8 codepoint.
 * @param   text       Text cursor, advanced on success.
 * @param   codepoint  Decoded Unicode codepoint.
 * @return  1 when one byte sequence was consumed, otherwise 0 at string end.
 */
static uint8_t SSP_TFT_DRAW_DecodeUTF8(const char** text, uint32_t* codepoint)
{
    const uint8_t* bytes;

    bytes = (const uint8_t*)*text;
    if (bytes[0] == 0u)
    {
        return 0u;
    }

    if (bytes[0] < 0x80u)
    {
        *codepoint = (uint32_t)bytes[0];
        *text = (const char*)&bytes[1];
        return 1u;
    }

    if (((bytes[0] & 0xE0u) == 0xC0u) &&
        (bytes[1] != 0u) &&
        ((bytes[1] & 0xC0u) == 0x80u))
    {
        *codepoint = (((uint32_t)(bytes[0] & 0x1Fu)) << 6) |
                     ((uint32_t)(bytes[1] & 0x3Fu));
        *text = (const char*)&bytes[2];
        return 1u;
    }

    if (((bytes[0] & 0xF0u) == 0xE0u) &&
        (bytes[1] != 0u) &&
        (bytes[2] != 0u) &&
        ((bytes[1] & 0xC0u) == 0x80u) &&
        ((bytes[2] & 0xC0u) == 0x80u))
    {
        *codepoint = (((uint32_t)(bytes[0] & 0x0Fu)) << 12) |
                     (((uint32_t)(bytes[1] & 0x3Fu)) << 6) |
                     ((uint32_t)(bytes[2] & 0x3Fu));
        *text = (const char*)&bytes[3];
        return 1u;
    }

    if (((bytes[0] & 0xF8u) == 0xF0u) &&
        (bytes[1] != 0u) &&
        (bytes[2] != 0u) &&
        (bytes[3] != 0u) &&
        ((bytes[1] & 0xC0u) == 0x80u) &&
        ((bytes[2] & 0xC0u) == 0x80u) &&
        ((bytes[3] & 0xC0u) == 0x80u))
    {
        *codepoint = (((uint32_t)(bytes[0] & 0x07u)) << 18) |
                     (((uint32_t)(bytes[1] & 0x3Fu)) << 12) |
                     (((uint32_t)(bytes[2] & 0x3Fu)) << 6) |
                     ((uint32_t)(bytes[3] & 0x3Fu));
        *text = (const char*)&bytes[4];
        return 1u;
    }

    *codepoint = (uint32_t)bytes[0];
    *text = (const char*)&bytes[1];
    return 1u;
}

/**
 * @brief   Find one glyph in a bitmap font.
 * @param   font       Bitmap font descriptor.
 * @param   codepoint  Unicode codepoint.
 * @return  Glyph descriptor when present, otherwise NULL.
 */
static const tSSPTFTDrawBitmapGlyph_t* SSP_TFT_DRAW_FindFontGlyph(const tSSPTFTDrawBitmapFont_t* font,
                                                                  uint32_t codepoint)
{
    uint8_t glyph_index;

    for (glyph_index = 0u; glyph_index < font->GlyphCount; glyph_index++)
    {
        if (font->GlyphList[glyph_index].CodePoint == codepoint)
        {
            return &font->GlyphList[glyph_index];
        }
    }

    return NULL;
}

/**
 * @brief   Read one source font coverage pixel.
 * @param   font   Packed coverage font descriptor.
 * @param   glyph  Glyph descriptor.
 * @param   x      Source glyph x.
 * @param   y      Source glyph y.
 * @return  Source coverage, 0 to SSP_TFT_DRAW_FONT_COVERAGE_MAX.
 */
static uint8_t SSP_TFT_DRAW_ReadFontGlyphCoverage(const tSSPTFTDrawBitmapFont_t* font,
                                                  const tSSPTFTDrawBitmapGlyph_t* glyph,
                                                  uint16_t x,
                                                  uint16_t y)
{
    uint32_t pixel_offset;
    uint8_t data;
    uint8_t shift;

    if ((x >= (uint16_t)glyph->Width) || (y >= (uint16_t)glyph->Height))
    {
        return 0u;
    }

    pixel_offset = ((uint32_t)glyph->BitmapOffset * 4u) +
                   ((uint32_t)y * (uint32_t)glyph->Width) +
                   (uint32_t)x;
    data = font->Bitmap[pixel_offset >> 2];
    shift = (uint8_t)((3u - (uint8_t)(pixel_offset & 0x03u)) * 2u);

    return (uint8_t)((data >> shift) & 0x03u);
}

/**
 * @brief   Blend a text foreground color over an opaque background.
 * @param   bg_color      Background RGB565 color.
 * @param   text_color    Text RGB565 color.
 * @param   text_weight   Text coverage, 0 to SSP_TFT_DRAW_FONT_AA_SAMPLE_MAX.
 * @return  Blended RGB565 color.
 */
static uint16_t SSP_TFT_DRAW_BlendFontRGB565(uint16_t bg_color, uint16_t text_color, uint8_t text_weight)
{
    uint8_t bg_weight;
    uint32_t r;
    uint32_t g;
    uint32_t b;

    if (text_weight == 0u)
    {
        return bg_color;
    }
    if (text_weight >= SSP_TFT_DRAW_FONT_AA_SAMPLE_MAX)
    {
        return text_color;
    }

    bg_weight = (uint8_t)(SSP_TFT_DRAW_FONT_AA_SAMPLE_MAX - text_weight);

    r = (uint32_t)((bg_color >> 11) & 0x1Fu) * bg_weight;
    r += (uint32_t)((text_color >> 11) & 0x1Fu) * text_weight;
    r = (r + (SSP_TFT_DRAW_FONT_AA_SAMPLE_MAX / 2u)) / SSP_TFT_DRAW_FONT_AA_SAMPLE_MAX;

    g = (uint32_t)((bg_color >> 5) & 0x3Fu) * bg_weight;
    g += (uint32_t)((text_color >> 5) & 0x3Fu) * text_weight;
    g = (g + (SSP_TFT_DRAW_FONT_AA_SAMPLE_MAX / 2u)) / SSP_TFT_DRAW_FONT_AA_SAMPLE_MAX;

    b = (uint32_t)(bg_color & 0x1Fu) * bg_weight;
    b += (uint32_t)(text_color & 0x1Fu) * text_weight;
    b = (b + (SSP_TFT_DRAW_FONT_AA_SAMPLE_MAX / 2u)) / SSP_TFT_DRAW_FONT_AA_SAMPLE_MAX;

    return (uint16_t)((r << 11) | (g << 5) | b);
}

/**
 * @brief   Bilinear sample one scaled 2bpp coverage glyph.
 * @param   font      Packed coverage font descriptor.
 * @param   glyph     Glyph descriptor.
 * @param   src_x_fp  Source x in 8.8 fixed-point coordinates.
 * @param   src_y_fp  Source y in 8.8 fixed-point coordinates.
 * @return  Scaled coverage, 0 to SSP_TFT_DRAW_FONT_AA_SAMPLE_MAX.
 */
static uint8_t SSP_TFT_DRAW_SampleFontGlyphCoverage(const tSSPTFTDrawBitmapFont_t* font,
                                                    const tSSPTFTDrawBitmapGlyph_t* glyph,
                                                    uint32_t src_x_fp,
                                                    uint32_t src_y_fp)
{
    uint16_t x0;
    uint16_t x1;
    uint16_t y0;
    uint16_t y1;
    uint32_t frac_x;
    uint32_t frac_y;
    uint32_t inv_x;
    uint32_t inv_y;
    uint32_t top;
    uint32_t bottom;
    uint32_t mixed;

    if ((glyph->Width == 0u) || (glyph->Height == 0u))
    {
        return 0u;
    }

    x0 = (uint16_t)(src_x_fp >> 8);
    y0 = (uint16_t)(src_y_fp >> 8);
    frac_x = src_x_fp & 0xFFu;
    frac_y = src_y_fp & 0xFFu;

    if (x0 >= (uint16_t)glyph->Width)
    {
        x0 = (uint16_t)glyph->Width - 1u;
        frac_x = 0u;
    }
    if (y0 >= (uint16_t)glyph->Height)
    {
        y0 = (uint16_t)glyph->Height - 1u;
        frac_y = 0u;
    }

    x1 = (uint16_t)(x0 + 1u);
    y1 = (uint16_t)(y0 + 1u);
    if (x1 >= (uint16_t)glyph->Width)
    {
        x1 = x0;
        frac_x = 0u;
    }
    if (y1 >= (uint16_t)glyph->Height)
    {
        y1 = y0;
        frac_y = 0u;
    }

    inv_x = 256u - frac_x;
    inv_y = 256u - frac_y;

    top = ((uint32_t)SSP_TFT_DRAW_ReadFontGlyphCoverage(font, glyph, x0, y0) * inv_x) +
          ((uint32_t)SSP_TFT_DRAW_ReadFontGlyphCoverage(font, glyph, x1, y0) * frac_x);
    bottom = ((uint32_t)SSP_TFT_DRAW_ReadFontGlyphCoverage(font, glyph, x0, y1) * inv_x) +
             ((uint32_t)SSP_TFT_DRAW_ReadFontGlyphCoverage(font, glyph, x1, y1) * frac_x);
    mixed = (top * inv_y) + (bottom * frac_y);

    mixed = (mixed * SSP_TFT_DRAW_FONT_AA_SAMPLE_MAX) +
            (((uint32_t)SSP_TFT_DRAW_FONT_COVERAGE_MAX * 65536u) / 2u);
    mixed /= ((uint32_t)SSP_TFT_DRAW_FONT_COVERAGE_MAX * 65536u);
    if (mixed > SSP_TFT_DRAW_FONT_AA_SAMPLE_MAX)
    {
        mixed = SSP_TFT_DRAW_FONT_AA_SAMPLE_MAX;
    }

    return (uint8_t)mixed;
}

/**
 * @brief   Draw one scaled 2bpp coverage glyph.
 * @param   x           Glyph advance-cell left coordinate.
 * @param   y           Text line top coordinate.
 * @param   font        Coverage font descriptor.
 * @param   glyph       Glyph descriptor.
 * @param   font_size   Requested font size.
 * @param   bg_color    Edge blending background RGB565 color.
 * @param   text_color  Character foreground RGB565 color.
 * @note    Fully transparent pixels are skipped, so this function does not repaint the character-cell background.
 */
static void SSP_TFT_DRAW_DrawScaledFontGlyph(int32_t x,
                                             int32_t y,
                                             const tSSPTFTDrawBitmapFont_t* font,
                                             const tSSPTFTDrawBitmapGlyph_t* glyph,
                                             uint16_t font_size,
                                             uint16_t bg_color,
                                             uint16_t text_color)
{
    uint16_t draw_width;
    uint16_t draw_height;
    int32_t area_x0;
    int32_t area_y0;
    int32_t area_x1;
    int32_t area_y1;
    int32_t draw_x0;
    int32_t draw_y0;
    int32_t draw_x1;
    int32_t draw_y1;
    int32_t row;
    uint16_t write_width;
    uint16_t col;
    uint16_t local_x_start;
    uint16_t local_y_start;
    uint16_t local_y;
    uint8_t coverage;
    uint16_t color;
    uint16_t run_width;
    int32_t run_start;
    uint32_t src_x_step;
    uint32_t src_y_step;
    uint32_t src_x_fp;
    uint32_t src_y_fp;

    draw_width = SSP_TFT_DRAW_ScaleFontMetric(glyph->Width, font_size, font->BaseSize);
    draw_height = SSP_TFT_DRAW_ScaleFontMetric(glyph->Height, font_size, font->BaseSize);
    if ((draw_width == 0u) || (draw_height == 0u))
    {
        return;
    }

    area_x0 = x + (int32_t)SSP_TFT_DRAW_ScaleFontOffset(glyph->OffsetX, font_size, font->BaseSize);
    area_y0 = y + (int32_t)SSP_TFT_DRAW_ScaleFontOffset(glyph->OffsetY, font_size, font->BaseSize);
    area_x1 = area_x0 + (int32_t)draw_width - 1;
    area_y1 = area_y0 + (int32_t)draw_height - 1;
    draw_x0 = area_x0;
    draw_y0 = area_y0;
    draw_x1 = area_x1;
    draw_y1 = area_y1;

    if ((draw_x1 < 0) ||
        (draw_y1 < 0) ||
        (draw_x0 >= (int32_t)SSP_TFT_DRAW_LOGICAL_WIDTH) ||
        (draw_y0 >= (int32_t)SSP_TFT_DRAW_LOGICAL_HEIGHT))
    {
        return;
    }

    if (draw_x0 < 0)
    {
        draw_x0 = 0;
    }
    if (draw_y0 < 0)
    {
        draw_y0 = 0;
    }
    if (draw_x1 >= (int32_t)SSP_TFT_DRAW_LOGICAL_WIDTH)
    {
        draw_x1 = (int32_t)SSP_TFT_DRAW_LOGICAL_WIDTH - 1;
    }
    if (draw_y1 >= (int32_t)SSP_TFT_DRAW_LOGICAL_HEIGHT)
    {
        draw_y1 = (int32_t)SSP_TFT_DRAW_LOGICAL_HEIGHT - 1;
    }

    write_width = (uint16_t)(draw_x1 - draw_x0 + 1);
    local_x_start = (uint16_t)(draw_x0 - area_x0);
    local_y_start = (uint16_t)(draw_y0 - area_y0);
    src_x_step = (((uint32_t)glyph->Width) << 8) / (uint32_t)draw_width;
    src_y_step = (((uint32_t)glyph->Height) << 8) / (uint32_t)draw_height;
    if (src_x_step == 0u)
    {
        src_x_step = 1u;
    }
    if (src_y_step == 0u)
    {
        src_y_step = 1u;
    }

    for (row = draw_y0; row <= draw_y1; row++)
    {
        local_y = (uint16_t)(local_y_start + (uint16_t)(row - draw_y0));
        src_y_fp = (uint32_t)local_y * src_y_step;
        src_x_fp = (uint32_t)local_x_start * src_x_step;
        run_width = 0u;
        run_start = draw_x0;

        for (col = 0u; col < write_width; col++)
        {
            coverage = SSP_TFT_DRAW_SampleFontGlyphCoverage(font, glyph, src_x_fp, src_y_fp);
            src_x_fp += src_x_step;

            if (coverage == 0u)
            {
                if (run_width != 0u)
                {
                    SSP_TFT_DRAW_WriteLogicalRun(run_start, row, gsSSPTFTDrawLineBuffer, run_width);
                    run_width = 0u;
                }
            }
            else
            {
                if (run_width == 0u)
                {
                    run_start = draw_x0 + (int32_t)col;
                }

                color = SSP_TFT_DRAW_BlendFontRGB565(bg_color, text_color, coverage);
                gsSSPTFTDrawLineBuffer[(uint16_t)(run_width * 2u)] = (uint8_t)(color >> 8);
                gsSSPTFTDrawLineBuffer[(uint16_t)(run_width * 2u + 1u)] = (uint8_t)color;
                run_width++;
            }
        }

        if (run_width != 0u)
        {
            SSP_TFT_DRAW_WriteLogicalRun(run_start, row, gsSSPTFTDrawLineBuffer, run_width);
        }
    }
}

/**
 * @brief   Calculate one single-line Gilroy text drawing size.
 * @param   text         UTF-8 text string.
 * @param   font_size    Requested font size in pixels.
 * @param   text_width   Calculated text advance width.
 * @param   text_height  Calculated text line height.
 * @return  1 when all glyphs were found, otherwise 0.
 * @note    Width calculation matches SSP_TFT_DRAW_DrawGilroyText().
 */
static uint8_t SSP_TFT_DRAW_CalcGilroyTextSize(const char* text,
                                               uint16_t font_size,
                                               uint16_t* text_width,
                                               uint16_t* text_height)
{
    const tSSPTFTDrawBitmapFont_t* font;
    const tSSPTFTDrawBitmapGlyph_t* glyph;
    const char* text_cursor;
    uint32_t codepoint;
    uint32_t width_sum;
    uint16_t advance;
    uint8_t result;

    if ((text == NULL) || (text_width == NULL) || (text_height == NULL) || (font_size == 0u))
    {
        return 0u;
    }

    font = &gSSPTFTDrawGilroyRegularFont;
    *text_width = 0u;
    *text_height = SSP_TFT_DRAW_ScaleFontMetric(font->LineHeight, font_size, font->BaseSize);
    if (*text_height == 0u)
    {
        return 0u;
    }

    text_cursor = text;
    width_sum = 0u;
    result = 1u;

    while (SSP_TFT_DRAW_DecodeUTF8(&text_cursor, &codepoint) != 0u)
    {
        if ((codepoint == (uint32_t)'\r') || (codepoint == (uint32_t)'\n'))
        {
            break;
        }

        if (codepoint == (uint32_t)' ')
        {
            advance = SSP_TFT_DRAW_ScaleFontMetric((uint8_t)(font->BaseSize / 2u), font_size, font->BaseSize);
        }
        else
        {
            glyph = SSP_TFT_DRAW_FindFontGlyph(font, codepoint);
            if (glyph == NULL)
            {
                advance = SSP_TFT_DRAW_ScaleFontMetric((uint8_t)(font->BaseSize / 2u), font_size, font->BaseSize);
                result = 0u;
            }
            else
            {
                advance = SSP_TFT_DRAW_ScaleFontMetric(glyph->Advance, font_size, font->BaseSize);
            }
        }

        width_sum += (uint32_t)advance;
        if (width_sum > 0xFFFFu)
        {
            width_sum = 0xFFFFu;
            break;
        }
    }

    if (width_sum == 0u)
    {
        return 0u;
    }

    *text_width = (uint16_t)width_sum;

    return result;
}

uint8_t SSP_TFT_DRAW_DrawGilroyText(uint16_t x,
                                    uint16_t y,
                                    const char* text,
                                    uint16_t font_size,
                                    uint16_t bg_color,
                                    uint16_t text_color)
{
    const tSSPTFTDrawBitmapFont_t* font;
    const tSSPTFTDrawBitmapGlyph_t* glyph;
    const char* text_cursor;
    uint32_t codepoint;
    int32_t cursor_x;
    uint16_t advance;
    uint8_t result;

    if ((SSP_TFT_DRAW_BSP_IS_READY() == 0u) || (text == NULL) || (font_size == 0u))
    {
        return 0u;
    }
    if ((x >= (uint16_t)SSP_TFT_DRAW_LOGICAL_WIDTH) || (y >= (uint16_t)SSP_TFT_DRAW_LOGICAL_HEIGHT))
    {
        return 1u;
    }

    font = &gSSPTFTDrawGilroyRegularFont;
    text_cursor = text;
    cursor_x = (int32_t)x;
    result = 1u;

    while (SSP_TFT_DRAW_DecodeUTF8(&text_cursor, &codepoint) != 0u)
    {
        if ((codepoint == (uint32_t)'\r') || (codepoint == (uint32_t)'\n'))
        {
            break;
        }

        if (codepoint == (uint32_t)' ')
        {
            advance = SSP_TFT_DRAW_ScaleFontMetric((uint8_t)(font->BaseSize / 2u), font_size, font->BaseSize);
            cursor_x += (int32_t)advance;
        }
        else
        {
            glyph = SSP_TFT_DRAW_FindFontGlyph(font, codepoint);
            if (glyph == NULL)
            {
                advance = SSP_TFT_DRAW_ScaleFontMetric((uint8_t)(font->BaseSize / 2u), font_size, font->BaseSize);
                cursor_x += (int32_t)advance;
                result = 0u;
            }
            else
            {
                SSP_TFT_DRAW_DrawScaledFontGlyph(cursor_x, (int32_t)y, font, glyph, font_size, bg_color, text_color);
                advance = SSP_TFT_DRAW_ScaleFontMetric(glyph->Advance, font_size, font->BaseSize);
                cursor_x += (int32_t)advance;
            }
        }

        if (cursor_x >= (int32_t)SSP_TFT_DRAW_LOGICAL_WIDTH)
        {
            break;
        }
    }

    return result;
}

uint8_t SSP_TFT_DRAW_DrawGilroyTextCenterTop(uint16_t center_x,
                                             uint16_t top_y,
                                             uint16_t* rect_x0,
                                             uint16_t* rect_y0,
                                             uint16_t* rect_x1,
                                             uint16_t* rect_y1,
                                             const char* text,
                                             uint16_t font_size,
                                             uint16_t bg_color,
                                             uint16_t text_color)
{
    uint16_t text_width;
    uint16_t text_height;
    int32_t safe_center_x;
    int32_t area_x0;
    int32_t area_y0;
    int32_t area_x1;
    int32_t area_y1;
    uint8_t size_result;
    uint8_t draw_result;

    if ((rect_x0 == NULL) || (rect_y0 == NULL) || (rect_x1 == NULL) || (rect_y1 == NULL))
    {
        return 0u;
    }

    *rect_x0 = 0u;
    *rect_y0 = 0u;
    *rect_x1 = 0u;
    *rect_y1 = 0u;

    if ((SSP_TFT_DRAW_BSP_IS_READY() == 0u) || (text == NULL) || (font_size == 0u))
    {
        return 0u;
    }
    if (top_y >= (uint16_t)SSP_TFT_DRAW_LOGICAL_HEIGHT)
    {
        return 0u;
    }

    size_result = SSP_TFT_DRAW_CalcGilroyTextSize(text, font_size, &text_width, &text_height);
    if ((text_width == 0u) || (text_height == 0u))
    {
        return 0u;
    }

    safe_center_x = (int32_t)center_x;
    if (safe_center_x >= (int32_t)SSP_TFT_DRAW_LOGICAL_WIDTH)
    {
        safe_center_x = (int32_t)SSP_TFT_DRAW_LOGICAL_WIDTH - 1;
    }

    if ((uint32_t)text_width >= (uint32_t)SSP_TFT_DRAW_LOGICAL_WIDTH)
    {
        area_x0 = 0;
        area_x1 = (int32_t)SSP_TFT_DRAW_LOGICAL_WIDTH - 1;
    }
    else
    {
        area_x0 = safe_center_x - ((int32_t)text_width / 2);
        area_x1 = area_x0 + (int32_t)text_width - 1;
        if (area_x0 < 0)
        {
            area_x0 = 0;
            area_x1 = (int32_t)text_width - 1;
        }
        if (area_x1 >= (int32_t)SSP_TFT_DRAW_LOGICAL_WIDTH)
        {
            area_x1 = (int32_t)SSP_TFT_DRAW_LOGICAL_WIDTH - 1;
            area_x0 = area_x1 - (int32_t)text_width + 1;
        }
    }

    area_y0 = (int32_t)top_y;
    area_y1 = area_y0 + (int32_t)text_height - 1;
    if (area_y1 >= (int32_t)SSP_TFT_DRAW_LOGICAL_HEIGHT)
    {
        area_y1 = (int32_t)SSP_TFT_DRAW_LOGICAL_HEIGHT - 1;
    }

    *rect_x0 = (uint16_t)area_x0;
    *rect_y0 = (uint16_t)area_y0;
    *rect_x1 = (uint16_t)area_x1;
    *rect_y1 = (uint16_t)area_y1;

    SSP_TFT_DRAW_FillLogicalArea(area_x0, area_y0, area_x1, area_y1, bg_color);
    draw_result = SSP_TFT_DRAW_DrawGilroyText((uint16_t)area_x0,
                                              (uint16_t)area_y0,
                                              text,
                                              font_size,
                                              bg_color,
                                              text_color);

    return ((size_result != 0u) && (draw_result != 0u)) ? 1u : 0u;
}

/**
 * @brief   Build one RGB565 QRCode output line.
 * @param   qrcode      QRCode descriptor.
 * @param   qr_x_start  X offset inside the 120x120 QRCode output area.
 * @param   qr_y        Y offset inside the 120x120 QRCode output area.
 * @param   width       Number of output pixels to build.
 */
static void SSP_TFT_DRAW_BuildQRCodeLine(QRCode* qrcode, uint16_t qr_x_start, uint16_t qr_y, uint16_t width)
{
    uint16_t col;
    uint16_t qr_x;
    uint16_t module_x;
    uint16_t module_y;
    uint16_t color;

    for (col = 0u; col < width; col++)
    {
        qr_x = (uint16_t)(qr_x_start + col);
        color = SSP_TFT_DRAW_COLOR_WHITE;

        if ((qr_x >= SSP_TFT_DRAW_QRCODE_MARGIN_LEFT_PIXELS) &&
            (qr_y >= SSP_TFT_DRAW_QRCODE_MARGIN_TOP_PIXELS))
        {
            module_x = (uint16_t)((qr_x - SSP_TFT_DRAW_QRCODE_MARGIN_LEFT_PIXELS) / SSP_TFT_DRAW_QRCODE_SCALE);
            module_y = (uint16_t)((qr_y - SSP_TFT_DRAW_QRCODE_MARGIN_TOP_PIXELS) / SSP_TFT_DRAW_QRCODE_SCALE);

            if ((module_x < qrcode->size) &&
                (module_y < qrcode->size) &&
                (qrcode_getModule(qrcode, (uint8_t)module_x, (uint8_t)module_y) != false))
            {
                color = SSP_TFT_DRAW_COLOR_BLACK;
            }
        }

        gsSSPTFTDrawLineBuffer[(uint16_t)(col * 2u)] = (uint8_t)(color >> 8);
        gsSSPTFTDrawLineBuffer[(uint16_t)(col * 2u + 1u)] = (uint8_t)color;
    }
}

uint8_t SSP_TFT_DRAW_DrawQRCode(uint16_t x, uint16_t y, const char* text)
{
    QRCode qrcode;
    int32_t area_x0;
    int32_t area_y0;
    int32_t area_x1;
    int32_t area_y1;
    int32_t draw_x0;
    int32_t draw_y0;
    int32_t draw_x1;
    int32_t draw_y1;
    int32_t row;
    uint16_t draw_width;
    uint16_t qr_x_start;
    uint16_t qr_y;
    uint32_t start_tick;
    uint32_t cost_ms;
    int8_t ret;

    if ((SSP_TFT_DRAW_BSP_IS_READY() == 0u) || (text == NULL))
    {
        return 0u;
    }

    start_tick = sys_gettick();
    ret = qrcode_initText(&qrcode, gsSSPTFTDrawQRCodeBuffer, SSP_TFT_DRAW_QRCODE_VERSION, SSP_TFT_DRAW_QRCODE_ECC, text);
    cost_ms = (uint32_t)(sys_gettick() - start_tick);

    if (ret != 0)
    {
        LOG_E("QRCODE init failed:%d", ret);
        return 0u;
    }

    SSP_TFT_DRAW_LOG("QRCODE calc time:%ums, version:%u, size:%u\r\n", cost_ms, qrcode.version, qrcode.size);

    area_x0 = (int32_t)x;
    area_y0 = (int32_t)y;
    area_x1 = area_x0 + (int32_t)SSP_TFT_DRAW_QRCODE_PIXEL_SIZE - 1;
    area_y1 = area_y0 + (int32_t)SSP_TFT_DRAW_QRCODE_PIXEL_SIZE - 1;
    draw_x0 = area_x0;
    draw_y0 = area_y0;
    draw_x1 = area_x1;
    draw_y1 = area_y1;

    if ((draw_x1 < 0) ||
        (draw_y1 < 0) ||
        (draw_x0 >= (int32_t)SSP_TFT_DRAW_BSP_WIDTH) ||
        (draw_y0 >= (int32_t)SSP_TFT_DRAW_BSP_HEIGHT))
    {
        return 1u;
    }

    if (draw_x0 < 0)
    {
        draw_x0 = 0;
    }
    if (draw_y0 < 0)
    {
        draw_y0 = 0;
    }
    if (draw_x1 >= (int32_t)SSP_TFT_DRAW_BSP_WIDTH)
    {
        draw_x1 = (int32_t)SSP_TFT_DRAW_BSP_WIDTH - 1;
    }
    if (draw_y1 >= (int32_t)SSP_TFT_DRAW_BSP_HEIGHT)
    {
        draw_y1 = (int32_t)SSP_TFT_DRAW_BSP_HEIGHT - 1;
    }

    draw_width = (uint16_t)(draw_x1 - draw_x0 + 1);
    qr_x_start = (uint16_t)(draw_x0 - area_x0);

    SSP_TFT_DRAW_BSP_SET_WINDOW((uint16_t)draw_x0, (uint16_t)draw_y0, (uint16_t)draw_x1, (uint16_t)draw_y1);

    for (row = draw_y0; row <= draw_y1; row++)
    {
        qr_y = (uint16_t)(row - area_y0);
        SSP_TFT_DRAW_BuildQRCodeLine(&qrcode, qr_x_start, qr_y, draw_width);
        SSP_TFT_DRAW_BSP_WRITE_DATA_BUFFER(gsSSPTFTDrawLineBuffer, (uint16_t)(draw_width * 2u));
    }

    return 1u;
}

/**
 * @brief   Get sine value for one degree angle.
 * @param   angle  Angle in degrees.
 * @return  Sine value scaled by SSP_TFT_DRAW_RING_TRIG_SCALE.
 */
static int16_t SSP_TFT_DRAW_SinDeg(uint16_t angle)
{
    angle = (uint16_t)(angle % 360u);

    if (angle <= 90u)
    {
        return gsSSPTFTDrawSin90Table[angle];
    }
    if (angle <= 180u)
    {
        return gsSSPTFTDrawSin90Table[180u - angle];
    }
    if (angle <= 270u)
    {
        return (int16_t)(-gsSSPTFTDrawSin90Table[angle - 180u]);
    }

    return (int16_t)(-gsSSPTFTDrawSin90Table[360u - angle]);
}

/**
 * @brief   Get cosine value for one degree angle.
 * @param   angle  Angle in degrees.
 * @return  Cosine value scaled by SSP_TFT_DRAW_RING_TRIG_SCALE.
 */
static int16_t SSP_TFT_DRAW_CosDeg(uint16_t angle)
{
    return SSP_TFT_DRAW_SinDeg((uint16_t)(angle + 90u));
}

/**
 * @brief   Build one cached active-arc context.
 * @param   percent  Progress percent, 0 to 100.
 * @param   context  Returned arc context.
 */
static void SSP_TFT_DRAW_InitRingArcContext(uint8_t percent, tSSPTFTDrawRingArcContext_t* context)
{
    if (percent > 100u)
    {
        percent = 100u;
    }

    context->Percent = percent;
    context->ActiveAngle = (uint16_t)(((uint32_t)percent * 360u) / 100u);
    context->VectorX = (int32_t)SSP_TFT_DRAW_SinDeg(context->ActiveAngle);
    context->VectorY = -(int32_t)SSP_TFT_DRAW_CosDeg(context->ActiveAngle);
}

/**
 * @brief   Calculate angular active coverage for one pixel.
 * @param   dx       X vector from ring center.
 * @param   cross    Center-sample cross product.
 * @param   context  Cached arc context.
 * @return  Active angular coverage, 0 to SSP_TFT_DRAW_RING_AA_SAMPLE_MAX.
 */
static uint8_t SSP_TFT_DRAW_CalcRingAngularWeight(int32_t dx,
                                                  int32_t cross,
                                                  const tSSPTFTDrawRingArcContext_t* context)
{
    int32_t dx4;
    int32_t cross4;
    uint8_t active_weight;

    if (context->Percent == 0u)
    {
        return 0u;
    }

    if (context->Percent >= 100u)
    {
        return SSP_TFT_DRAW_RING_AA_SAMPLE_MAX;
    }

    dx4 = dx * SSP_TFT_DRAW_RING_AA_SCALE;
    cross4 = cross * SSP_TFT_DRAW_RING_AA_SCALE;
    active_weight = 0u;

    if (context->ActiveAngle <= 180u)
    {
        active_weight += (((dx4 - 1) >= 0) && ((cross4 - context->VectorX + context->VectorY) <= 0)) ? 1u : 0u;
        active_weight += (((dx4 + 1) >= 0) && ((cross4 - context->VectorX - context->VectorY) <= 0)) ? 1u : 0u;
        active_weight += (((dx4 - 1) >= 0) && ((cross4 + context->VectorX + context->VectorY) <= 0)) ? 1u : 0u;
        active_weight += (((dx4 + 1) >= 0) && ((cross4 + context->VectorX - context->VectorY) <= 0)) ? 1u : 0u;
    }
    else
    {
        active_weight += (((dx4 - 1) >= 0) || ((cross4 - context->VectorX + context->VectorY) <= 0)) ? 1u : 0u;
        active_weight += (((dx4 + 1) >= 0) || ((cross4 - context->VectorX - context->VectorY) <= 0)) ? 1u : 0u;
        active_weight += (((dx4 - 1) >= 0) || ((cross4 + context->VectorX + context->VectorY) <= 0)) ? 1u : 0u;
        active_weight += (((dx4 + 1) >= 0) || ((cross4 + context->VectorX - context->VectorY) <= 0)) ? 1u : 0u;
    }

    return active_weight;
}

/**
 * @brief   Blend three RGB565 colors by four-subsample coverage.
 * @param   bg_color        Background RGB565 color.
 * @param   inactive_color  Inactive ring RGB565 color.
 * @param   active_color    Active ring RGB565 color.
 * @param   bg_weight       Background subsample count.
 * @param   inactive_weight Inactive subsample count.
 * @param   active_weight   Active subsample count.
 * @return  Blended RGB565 color.
 */
static uint16_t SSP_TFT_DRAW_BlendRGB565Coverage(uint16_t bg_color,
                                                 uint16_t inactive_color,
                                                 uint16_t active_color,
                                                 uint8_t bg_weight,
                                                 uint8_t inactive_weight,
                                                 uint8_t active_weight)
{
    uint32_t r;
    uint32_t g;
    uint32_t b;

    r = (uint32_t)((bg_color >> 11) & 0x1Fu) * bg_weight;
    r += (uint32_t)((inactive_color >> 11) & 0x1Fu) * inactive_weight;
    r += (uint32_t)((active_color >> 11) & 0x1Fu) * active_weight;
    r = (r + 2u) / SSP_TFT_DRAW_RING_AA_SAMPLE_MAX;

    g = (uint32_t)((bg_color >> 5) & 0x3Fu) * bg_weight;
    g += (uint32_t)((inactive_color >> 5) & 0x3Fu) * inactive_weight;
    g += (uint32_t)((active_color >> 5) & 0x3Fu) * active_weight;
    g = (g + 2u) / SSP_TFT_DRAW_RING_AA_SAMPLE_MAX;

    b = (uint32_t)(bg_color & 0x1Fu) * bg_weight;
    b += (uint32_t)(inactive_color & 0x1Fu) * inactive_weight;
    b += (uint32_t)(active_color & 0x1Fu) * active_weight;
    b = (b + 2u) / SSP_TFT_DRAW_RING_AA_SAMPLE_MAX;

    return (uint16_t)((r << 11) | (g << 5) | b);
}

/**
 * @brief   Round one scaled integer back to pixels.
 * @param   value  Scaled signed value.
 * @return  Rounded integer value.
 */
static int32_t SSP_TFT_DRAW_RoundTrigValue(int32_t value)
{
    if (value >= 0)
    {
        return (value + (SSP_TFT_DRAW_RING_TRIG_SCALE / 2)) / SSP_TFT_DRAW_RING_TRIG_SCALE;
    }

    return -((-value + (SSP_TFT_DRAW_RING_TRIG_SCALE / 2)) / SSP_TFT_DRAW_RING_TRIG_SCALE);
}

/**
 * @brief   Include one ring polar point in a bounding rectangle.
 * @param   center_x  Ring center x.
 * @param   center_y  Ring center y.
 * @param   radius    Point radius.
 * @param   angle     Clockwise angle from screen top.
 * @param   min_x     Minimum x accumulator.
 * @param   min_y     Minimum y accumulator.
 * @param   max_x     Maximum x accumulator.
 * @param   max_y     Maximum y accumulator.
 */
static void SSP_TFT_DRAW_IncludeRingAnglePoint(int32_t center_x,
                                               int32_t center_y,
                                               uint16_t radius,
                                               uint16_t angle,
                                               int32_t* min_x,
                                               int32_t* min_y,
                                               int32_t* max_x,
                                               int32_t* max_y)
{
    int32_t point_x;
    int32_t point_y;

    point_x = center_x + SSP_TFT_DRAW_RoundTrigValue((int32_t)radius * SSP_TFT_DRAW_SinDeg(angle));
    point_y = center_y - SSP_TFT_DRAW_RoundTrigValue((int32_t)radius * SSP_TFT_DRAW_CosDeg(angle));

    if (point_x < *min_x)
    {
        *min_x = point_x;
    }
    if (point_y < *min_y)
    {
        *min_y = point_y;
    }
    if (point_x > *max_x)
    {
        *max_x = point_x;
    }
    if (point_y > *max_y)
    {
        *max_y = point_y;
    }
}

/**
 * @brief   Include a cardinal outer-ring point when it is inside the changed angle span.
 * @param   start_angle  Changed span start angle.
 * @param   end_angle    Changed span end angle.
 * @param   angle        Cardinal angle to test.
 * @param   center_x     Ring center x.
 * @param   center_y     Ring center y.
 * @param   outer_radius Outer radius.
 * @param   min_x        Minimum x accumulator.
 * @param   min_y        Minimum y accumulator.
 * @param   max_x        Maximum x accumulator.
 * @param   max_y        Maximum y accumulator.
 */
static void SSP_TFT_DRAW_IncludeRingCardinalIfNeeded(uint16_t start_angle,
                                                     uint16_t end_angle,
                                                     uint16_t angle,
                                                     int32_t center_x,
                                                     int32_t center_y,
                                                     uint16_t outer_radius,
                                                     int32_t* min_x,
                                                     int32_t* min_y,
                                                     int32_t* max_x,
                                                     int32_t* max_y)
{
    if ((angle >= start_angle) && (angle <= end_angle))
    {
        SSP_TFT_DRAW_IncludeRingAnglePoint(center_x, center_y, outer_radius, angle, min_x, min_y, max_x, max_y);
    }
}

/**
 * @brief   Calculate the clipped bounding box of the changed ring arc.
 * @param   x             Ring center x.
 * @param   y             Ring center y.
 * @param   inner_radius  Inner radius.
 * @param   outer_radius  Outer radius.
 * @param   old_percent   Current on-screen percent.
 * @param   new_percent   Target percent.
 * @param   draw_x0       Clipped minimum x.
 * @param   draw_y0       Clipped minimum y.
 * @param   draw_x1       Clipped maximum x.
 * @param   draw_y1       Clipped maximum y.
 * @return  1 when a visible box exists, otherwise 0.
 */
static uint8_t SSP_TFT_DRAW_GetRingUpdateClip(uint16_t x,
                                              uint16_t y,
                                              uint16_t inner_radius,
                                              uint16_t outer_radius,
                                              uint8_t old_percent,
                                              uint8_t new_percent,
                                              int32_t* draw_x0,
                                              int32_t* draw_y0,
                                              int32_t* draw_x1,
                                              int32_t* draw_y1)
{
    int32_t min_x;
    int32_t min_y;
    int32_t max_x;
    int32_t max_y;
    uint16_t old_angle;
    uint16_t new_angle;
    uint16_t start_angle;
    uint16_t end_angle;

    old_angle = (uint16_t)(((uint32_t)old_percent * 360u) / 100u);
    new_angle = (uint16_t)(((uint32_t)new_percent * 360u) / 100u);
    if (old_angle == new_angle)
    {
        return 0u;
    }

    if (old_angle < new_angle)
    {
        start_angle = old_angle;
        end_angle = new_angle;
    }
    else
    {
        start_angle = new_angle;
        end_angle = old_angle;
    }

    min_x = 32767;
    min_y = 32767;
    max_x = -32768;
    max_y = -32768;

    SSP_TFT_DRAW_IncludeRingAnglePoint((int32_t)x, (int32_t)y, inner_radius, start_angle, &min_x, &min_y, &max_x, &max_y);
    SSP_TFT_DRAW_IncludeRingAnglePoint((int32_t)x, (int32_t)y, outer_radius, start_angle, &min_x, &min_y, &max_x, &max_y);
    SSP_TFT_DRAW_IncludeRingAnglePoint((int32_t)x, (int32_t)y, inner_radius, end_angle, &min_x, &min_y, &max_x, &max_y);
    SSP_TFT_DRAW_IncludeRingAnglePoint((int32_t)x, (int32_t)y, outer_radius, end_angle, &min_x, &min_y, &max_x, &max_y);

    SSP_TFT_DRAW_IncludeRingCardinalIfNeeded(start_angle, end_angle, 0u, (int32_t)x, (int32_t)y, outer_radius, &min_x, &min_y, &max_x, &max_y);
    SSP_TFT_DRAW_IncludeRingCardinalIfNeeded(start_angle, end_angle, 90u, (int32_t)x, (int32_t)y, outer_radius, &min_x, &min_y, &max_x, &max_y);
    SSP_TFT_DRAW_IncludeRingCardinalIfNeeded(start_angle, end_angle, 180u, (int32_t)x, (int32_t)y, outer_radius, &min_x, &min_y, &max_x, &max_y);
    SSP_TFT_DRAW_IncludeRingCardinalIfNeeded(start_angle, end_angle, 270u, (int32_t)x, (int32_t)y, outer_radius, &min_x, &min_y, &max_x, &max_y);
    SSP_TFT_DRAW_IncludeRingCardinalIfNeeded(start_angle, end_angle, 360u, (int32_t)x, (int32_t)y, outer_radius, &min_x, &min_y, &max_x, &max_y);

    min_x -= SSP_TFT_DRAW_RING_CLIP_MARGIN;
    min_y -= SSP_TFT_DRAW_RING_CLIP_MARGIN;
    max_x += SSP_TFT_DRAW_RING_CLIP_MARGIN;
    max_y += SSP_TFT_DRAW_RING_CLIP_MARGIN;

    if ((max_x < 0) ||
        (max_y < 0) ||
        (min_x >= (int32_t)SSP_TFT_DRAW_LOGICAL_WIDTH) ||
        (min_y >= (int32_t)SSP_TFT_DRAW_LOGICAL_HEIGHT))
    {
        return 0u;
    }

    if (min_x < 0)
    {
        min_x = 0;
    }
    if (min_y < 0)
    {
        min_y = 0;
    }
    if (max_x >= (int32_t)SSP_TFT_DRAW_LOGICAL_WIDTH)
    {
        max_x = (int32_t)SSP_TFT_DRAW_LOGICAL_WIDTH - 1;
    }
    if (max_y >= (int32_t)SSP_TFT_DRAW_LOGICAL_HEIGHT)
    {
        max_y = (int32_t)SSP_TFT_DRAW_LOGICAL_HEIGHT - 1;
    }

    *draw_x0 = min_x;
    *draw_y0 = min_y;
    *draw_x1 = max_x;
    *draw_y1 = max_y;

    return 1u;
}

/**
 * @brief   Calculate one half-pixel ring edge limit in squared 2x-radius units.
 * @param   radius       Integer radius in pixels.
 * @param   add_half_px  0 for radius - 0.5px, non-zero for radius + 0.5px.
 * @return  Squared limit in 2x-radius units.
 */
static uint32_t SSP_TFT_DRAW_CalcRingEdgeLimitSq4(uint16_t radius, uint8_t add_half_px)
{
    uint32_t radius2;

    radius2 = (uint32_t)radius * 2u;
    if (add_half_px == 0u)
    {
        if (radius2 != 0u)
        {
            radius2--;
        }
    }
    else
    {
        radius2++;
    }

    return radius2 * radius2;
}

/**
 * @brief   Calculate analytic ring coverage for one center-sampled pixel.
 * @param   radius_sq4      Pixel center radius squared in 2x-radius units.
 * @param   inner_low_sq4   Inner zero-coverage limit.
 * @param   inner_high_sq4  Inner full-coverage limit.
 * @param   outer_low_sq4   Outer full-coverage limit.
 * @param   outer_high_sq4  Outer zero-coverage limit.
 * @return  Ring coverage, 0 to SSP_TFT_DRAW_RING_AA_SAMPLE_MAX.
 */
static uint8_t SSP_TFT_DRAW_CalcRingCoverage(uint32_t radius_sq4,
                                             uint32_t inner_low_sq4,
                                             uint32_t inner_high_sq4,
                                             uint32_t outer_low_sq4,
                                             uint32_t outer_high_sq4)
{
    uint32_t inner_range;
    uint32_t outer_range;
    uint32_t coverage;
    uint32_t outer_coverage;

    if ((radius_sq4 >= outer_high_sq4) ||
        ((inner_high_sq4 != 0u) && (radius_sq4 <= inner_low_sq4)))
    {
        return 0u;
    }

    coverage = SSP_TFT_DRAW_RING_AA_SAMPLE_MAX;
    if ((inner_high_sq4 != 0u) && (radius_sq4 < inner_high_sq4))
    {
        inner_range = inner_high_sq4 - inner_low_sq4;
        coverage = ((radius_sq4 - inner_low_sq4) * SSP_TFT_DRAW_RING_AA_SAMPLE_MAX) + (inner_range / 2u);
        coverage /= inner_range;
    }

    if (radius_sq4 > outer_low_sq4)
    {
        outer_range = outer_high_sq4 - outer_low_sq4;
        outer_coverage = ((outer_high_sq4 - radius_sq4) * SSP_TFT_DRAW_RING_AA_SAMPLE_MAX) + (outer_range / 2u);
        outer_coverage /= outer_range;
        if (outer_coverage < coverage)
        {
            coverage = outer_coverage;
        }
    }

    if (coverage > SSP_TFT_DRAW_RING_AA_SAMPLE_MAX)
    {
        coverage = SSP_TFT_DRAW_RING_AA_SAMPLE_MAX;
    }

    return (uint8_t)coverage;
}

/**
 * @brief   Blend one analytic ring coverage sample.
 * @param   bg_color        Background RGB565 color.
 * @param   inactive_color  Inactive ring RGB565 color.
 * @param   active_color    Active ring RGB565 color.
 * @param   ring_weight     Ring coverage, 0 to SSP_TFT_DRAW_RING_AA_SAMPLE_MAX.
 * @param   active_weight   Active coverage, 0 to ring_weight.
 * @return  Blended RGB565 color.
 */
static uint16_t SSP_TFT_DRAW_BlendRingCoverage(uint16_t bg_color,
                                               uint16_t inactive_color,
                                               uint16_t active_color,
                                               uint8_t ring_weight,
                                               uint8_t active_weight)
{
    uint8_t bg_weight;
    uint8_t inactive_weight;

    if (ring_weight == 0u)
    {
        return bg_color;
    }

    if (active_weight > ring_weight)
    {
        active_weight = ring_weight;
    }

    bg_weight = (uint8_t)(SSP_TFT_DRAW_RING_AA_SAMPLE_MAX - ring_weight);
    inactive_weight = (uint8_t)(ring_weight - active_weight);

    return SSP_TFT_DRAW_BlendRGB565Coverage(bg_color,
                                            inactive_color,
                                            active_color,
                                            bg_weight,
                                            inactive_weight,
                                            active_weight);
}

void SSP_TFT_DRAW_DrawRingAA(uint16_t x,
                             uint16_t y,
                             uint16_t inner_radius,
                             uint16_t outer_radius,
                             uint8_t percent,
                             uint16_t active_color,
                             uint16_t inactive_color,
                             uint16_t bg_color)
{
    int32_t area_x0;
    int32_t area_y0;
    int32_t area_x1;
    int32_t area_y1;
    int32_t draw_x0;
    int32_t draw_y0;
    int32_t draw_x1;
    int32_t draw_y1;
    int32_t row;
    int32_t dx;
    int32_t dy;
    int32_t dx_sq;
    int32_t dy_sq;
    int32_t cross;
    uint32_t radius_sq4;
    uint32_t inner_low_sq4;
    uint32_t inner_high_sq4;
    uint32_t outer_low_sq4;
    uint32_t outer_high_sq4;
    uint16_t draw_width;
    uint16_t col;
    uint16_t color;
    uint8_t ring_weight;
    uint8_t active_weight;
    tSSPTFTDrawRingArcContext_t arc_context;
#if SSP_TFT_DRAW_RING_PERF_LOG_ENABLE
    uint32_t start_tick;
    uint32_t cost_ms;
    uint32_t draw_pixel_count;
    uint16_t draw_height;
#endif

    if ((SSP_TFT_DRAW_BSP_IS_READY() == 0u) || (outer_radius == 0u) || (inner_radius >= outer_radius))
    {
        return;
    }

    if (percent > 100u)
    {
        percent = 100u;
    }

#if SSP_TFT_DRAW_RING_PERF_LOG_ENABLE
    start_tick = sys_gettick();
#endif

    area_x0 = (int32_t)x - (int32_t)outer_radius;
    area_y0 = (int32_t)y - (int32_t)outer_radius;
    area_x1 = (int32_t)x + (int32_t)outer_radius;
    area_y1 = (int32_t)y + (int32_t)outer_radius;
    draw_x0 = area_x0;
    draw_y0 = area_y0;
    draw_x1 = area_x1;
    draw_y1 = area_y1;

    if ((draw_x1 < 0) ||
        (draw_y1 < 0) ||
        (draw_x0 >= (int32_t)SSP_TFT_DRAW_LOGICAL_WIDTH) ||
        (draw_y0 >= (int32_t)SSP_TFT_DRAW_LOGICAL_HEIGHT))
    {
        return;
    }

    if (draw_x0 < 0)
    {
        draw_x0 = 0;
    }
    if (draw_y0 < 0)
    {
        draw_y0 = 0;
    }
    if (draw_x1 >= (int32_t)SSP_TFT_DRAW_LOGICAL_WIDTH)
    {
        draw_x1 = (int32_t)SSP_TFT_DRAW_LOGICAL_WIDTH - 1;
    }
    if (draw_y1 >= (int32_t)SSP_TFT_DRAW_LOGICAL_HEIGHT)
    {
        draw_y1 = (int32_t)SSP_TFT_DRAW_LOGICAL_HEIGHT - 1;
    }

    draw_width = (uint16_t)(draw_x1 - draw_x0 + 1);
#if SSP_TFT_DRAW_RING_PERF_LOG_ENABLE
    draw_height = (uint16_t)(draw_y1 - draw_y0 + 1);
    draw_pixel_count = (uint32_t)draw_width * (uint32_t)draw_height;
#endif
    if (inner_radius == 0u)
    {
        inner_low_sq4 = 0u;
        inner_high_sq4 = 0u;
    }
    else
    {
        inner_low_sq4 = SSP_TFT_DRAW_CalcRingEdgeLimitSq4(inner_radius, 0u);
        inner_high_sq4 = SSP_TFT_DRAW_CalcRingEdgeLimitSq4(inner_radius, 1u);
    }
    outer_low_sq4 = SSP_TFT_DRAW_CalcRingEdgeLimitSq4(outer_radius, 0u);
    outer_high_sq4 = SSP_TFT_DRAW_CalcRingEdgeLimitSq4(outer_radius, 1u);
    SSP_TFT_DRAW_InitRingArcContext(percent, &arc_context);

    for (row = draw_y0; row <= draw_y1; row++)
    {
        dy = row - (int32_t)y;
        dy_sq = dy * dy;
        dx = draw_x0 - (int32_t)x;
        dx_sq = dx * dx;
        cross = (arc_context.VectorX * dy) - (arc_context.VectorY * dx);

        for (col = 0u; col < draw_width; col++)
        {
            radius_sq4 = (uint32_t)(dx_sq + dy_sq) << 2;
            ring_weight = SSP_TFT_DRAW_CalcRingCoverage(radius_sq4,
                                                        inner_low_sq4,
                                                        inner_high_sq4,
                                                        outer_low_sq4,
                                                        outer_high_sq4);
            active_weight = 0u;
            if (ring_weight != 0u)
            {
                active_weight = (uint8_t)((((uint16_t)ring_weight *
                                            SSP_TFT_DRAW_CalcRingAngularWeight(dx, cross, &arc_context)) +
                                           2u) /
                                          SSP_TFT_DRAW_RING_AA_SAMPLE_MAX);
            }
            color = SSP_TFT_DRAW_BlendRingCoverage(bg_color,
                                                   inactive_color,
                                                   active_color,
                                                   ring_weight,
                                                   active_weight);
            gsSSPTFTDrawLineBuffer[(uint16_t)(col * 2u)] = (uint8_t)(color >> 8);
            gsSSPTFTDrawLineBuffer[(uint16_t)(col * 2u + 1u)] = (uint8_t)color;

            dx_sq += (dx * 2) + 1;
            dx++;
            cross -= arc_context.VectorY;
        }

        SSP_TFT_DRAW_WriteLogicalRun(draw_x0, row, gsSSPTFTDrawLineBuffer, draw_width);
    }

#if SSP_TFT_DRAW_RING_PERF_LOG_ENABLE
    cost_ms = (uint32_t)(sys_gettick() - start_tick);
    SSP_TFT_DRAW_LOG("RingAA draw:%ums pct:%u box:%ux%u pix:%u\r\n",
                     cost_ms,
                     percent,
                     draw_width,
                     draw_height,
                     draw_pixel_count);
#endif
}

void SSP_TFT_DRAW_UpdateRingPercentAA(uint16_t x,
                                      uint16_t y,
                                      uint16_t inner_radius,
                                      uint16_t outer_radius,
                                      uint8_t old_percent,
                                      uint8_t new_percent,
                                      uint16_t active_color,
                                      uint16_t inactive_color,
                                      uint16_t bg_color)
{
    int32_t draw_x0;
    int32_t draw_y0;
    int32_t draw_x1;
    int32_t draw_y1;
    int32_t row;
    int32_t pixel_x;
    int32_t run_start;
    int32_t dx;
    int32_t dy;
    int32_t dx_sq;
    int32_t dy_sq;
    int32_t old_cross;
    int32_t new_cross;
    uint32_t radius_sq4;
    uint32_t inner_low_sq4;
    uint32_t inner_high_sq4;
    uint32_t outer_low_sq4;
    uint32_t outer_high_sq4;
    uint16_t col;
    uint16_t color;
    uint16_t run_width;
    uint8_t ring_weight;
    uint8_t old_active_weight;
    uint8_t new_active_weight;
    uint8_t run_open;
    tSSPTFTDrawRingArcContext_t old_context;
    tSSPTFTDrawRingArcContext_t new_context;
#if SSP_TFT_DRAW_RING_PERF_LOG_ENABLE
    uint32_t start_tick;
    uint32_t cost_ms;
    uint32_t update_pixel_count;
    uint32_t update_run_count;
    uint16_t draw_width;
    uint16_t draw_height;
#endif

    if ((SSP_TFT_DRAW_BSP_IS_READY() == 0u) || (outer_radius == 0u) || (inner_radius >= outer_radius))
    {
        return;
    }

    if (old_percent > 100u)
    {
        old_percent = 100u;
    }
    if (new_percent > 100u)
    {
        new_percent = 100u;
    }
    if (old_percent == new_percent)
    {
        return;
    }

#if SSP_TFT_DRAW_RING_PERF_LOG_ENABLE
    start_tick = sys_gettick();
    update_pixel_count = 0u;
    update_run_count = 0u;
#endif

    if (SSP_TFT_DRAW_GetRingUpdateClip(x,
                                       y,
                                       inner_radius,
                                       outer_radius,
                                       old_percent,
                                       new_percent,
                                       &draw_x0,
                                       &draw_y0,
                                       &draw_x1,
                                       &draw_y1) == 0u)
    {
        return;
    }

#if SSP_TFT_DRAW_RING_PERF_LOG_ENABLE
    draw_width = (uint16_t)(draw_x1 - draw_x0 + 1);
    draw_height = (uint16_t)(draw_y1 - draw_y0 + 1);
#endif

    if (inner_radius == 0u)
    {
        inner_low_sq4 = 0u;
        inner_high_sq4 = 0u;
    }
    else
    {
        inner_low_sq4 = SSP_TFT_DRAW_CalcRingEdgeLimitSq4(inner_radius, 0u);
        inner_high_sq4 = SSP_TFT_DRAW_CalcRingEdgeLimitSq4(inner_radius, 1u);
    }
    outer_low_sq4 = SSP_TFT_DRAW_CalcRingEdgeLimitSq4(outer_radius, 0u);
    outer_high_sq4 = SSP_TFT_DRAW_CalcRingEdgeLimitSq4(outer_radius, 1u);
    SSP_TFT_DRAW_InitRingArcContext(old_percent, &old_context);
    SSP_TFT_DRAW_InitRingArcContext(new_percent, &new_context);

    for (row = draw_y0; row <= draw_y1; row++)
    {
        run_open = 0u;
        run_width = 0u;
        run_start = draw_x0;
        dy = row - (int32_t)y;
        dy_sq = dy * dy;
        dx = draw_x0 - (int32_t)x;
        dx_sq = dx * dx;
        old_cross = (old_context.VectorX * dy) - (old_context.VectorY * dx);
        new_cross = (new_context.VectorX * dy) - (new_context.VectorY * dx);

        for (pixel_x = draw_x0; pixel_x <= draw_x1; pixel_x++)
        {
            radius_sq4 = (uint32_t)(dx_sq + dy_sq) << 2;
            ring_weight = SSP_TFT_DRAW_CalcRingCoverage(radius_sq4,
                                                        inner_low_sq4,
                                                        inner_high_sq4,
                                                        outer_low_sq4,
                                                        outer_high_sq4);
            old_active_weight = 0u;
            new_active_weight = 0u;
            if (ring_weight != 0u)
            {
                old_active_weight = (uint8_t)((((uint16_t)ring_weight *
                                                SSP_TFT_DRAW_CalcRingAngularWeight(dx, old_cross, &old_context)) +
                                               2u) /
                                              SSP_TFT_DRAW_RING_AA_SAMPLE_MAX);
                new_active_weight = (uint8_t)((((uint16_t)ring_weight *
                                                SSP_TFT_DRAW_CalcRingAngularWeight(dx, new_cross, &new_context)) +
                                               2u) /
                                              SSP_TFT_DRAW_RING_AA_SAMPLE_MAX);
            }

            if (old_active_weight != new_active_weight)
            {
                if (run_open == 0u)
                {
                    run_open = 1u;
                    run_start = pixel_x;
                    run_width = 0u;
                }

                color = SSP_TFT_DRAW_BlendRingCoverage(bg_color,
                                                       inactive_color,
                                                       active_color,
                                                       ring_weight,
                                                       new_active_weight);
                col = run_width;
                gsSSPTFTDrawLineBuffer[(uint16_t)(col * 2u)] = (uint8_t)(color >> 8);
                gsSSPTFTDrawLineBuffer[(uint16_t)(col * 2u + 1u)] = (uint8_t)color;
                run_width++;
#if SSP_TFT_DRAW_RING_PERF_LOG_ENABLE
                update_pixel_count++;
#endif
            }
            else if (run_open != 0u)
            {
                SSP_TFT_DRAW_WriteLogicalRun(run_start, row, gsSSPTFTDrawLineBuffer, run_width);
#if SSP_TFT_DRAW_RING_PERF_LOG_ENABLE
                update_run_count++;
#endif
                run_open = 0u;
                run_width = 0u;
            }
            else
            {
            }

            dx_sq += (dx * 2) + 1;
            dx++;
            old_cross -= old_context.VectorY;
            new_cross -= new_context.VectorY;
        }

        if (run_open != 0u)
        {
            SSP_TFT_DRAW_WriteLogicalRun(run_start, row, gsSSPTFTDrawLineBuffer, run_width);
#if SSP_TFT_DRAW_RING_PERF_LOG_ENABLE
            update_run_count++;
#endif
        }
    }

#if SSP_TFT_DRAW_RING_PERF_LOG_ENABLE
    cost_ms = (uint32_t)(sys_gettick() - start_tick);
    SSP_TFT_DRAW_LOG("RingAA update:%ums %u->%u box:%ux%u pix:%u runs:%u\r\n",
                     cost_ms,
                     old_percent,
                     new_percent,
                     draw_width,
                     draw_height,
                     update_pixel_count,
                     update_run_count);
#endif
}

void SSP_TFT_DRAW_UpdateRingPercent(uint16_t x,
                                    uint16_t y,
                                    uint16_t inner_radius,
                                    uint16_t outer_radius,
                                    uint8_t old_percent,
                                    uint8_t new_percent,
                                    uint16_t active_color,
                                    uint16_t inactive_color)
{
    SSP_TFT_DRAW_UpdateRingPercentAA(x,
                                     y,
                                     inner_radius,
                                     outer_radius,
                                     old_percent,
                                     new_percent,
                                     active_color,
                                     inactive_color,
                                     SSP_TFT_DRAW_RING_DEFAULT_BG_COLOR);
}

void SSP_TFT_DRAW_DrawRing(uint16_t x,
                           uint16_t y,
                           uint16_t inner_radius,
                           uint16_t outer_radius,
                           uint8_t percent,
                           uint16_t active_color,
                           uint16_t inactive_color)
{
    SSP_TFT_DRAW_DrawRingAA(x,
                            y,
                            inner_radius,
                            outer_radius,
                            percent,
                            active_color,
                            inactive_color,
                            SSP_TFT_DRAW_RING_DEFAULT_BG_COLOR);
}

void SSP_TFT_DRAW_Init(void)
{
}

#endif

