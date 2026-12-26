/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            SSP_TFT_DRAW_FONT.h
 * @brief           TFT coverage font resource module API.
 * @details         Provides static packed 2bpp font coverage descriptors used by SSP_TFT_DRAW.c.
 * @author          Codex
 * @version         V1.01
 * @date            2026-06-02
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
#ifndef __SSP_TFT_DRAW_FONT_H__
#define __SSP_TFT_DRAW_FONT_H__

#include <stdint.h>
#include "SSP_DEF.h"

#ifdef SSP_USED_MODULE_TFT_DRAW

/**
 * @brief   One glyph descriptor in a packed coverage font.
 */
typedef struct
{
    uint32_t CodePoint;
    uint16_t BitmapOffset;
    uint8_t Width;
    uint8_t Height;
    uint8_t Advance;
    int8_t OffsetX;
    int8_t OffsetY;
    uint8_t Reserved;
} tSSPTFTDrawBitmapGlyph_t;

/**
 * @brief   Packed 2bpp coverage font descriptor.
 * @note    Coverage values are stored MSB first, four pixels per byte.
 */
typedef struct
{
    uint8_t BaseSize;
    uint8_t LineHeight;
    uint8_t GlyphCount;
    const tSSPTFTDrawBitmapGlyph_t* GlyphList;
    const uint8_t* Bitmap;
} tSSPTFTDrawBitmapFont_t;

/**
 * @brief   Gilroy-Regular 32px coverage font resource.
 */
extern const tSSPTFTDrawBitmapFont_t gSSPTFTDrawGilroyRegularFont;

#endif

#endif
