/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            BSP_ST7735S.c
 * @brief           ST7735S 120x240 TFT low level driver.
 * @details         Provides controller initialization, command writes, data writes and address-window setup only.
 * @author          zhuyongjun@depower.com.cn
 * @version         V1.00
 * @date            2026-05-19
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#include "ProjectConfig.h"
#include "BSP_ST7735S.h"
#include "MSP_GPIO.h"
#include "MSP_SPI.h"

const uint8_t gBspST7735S_Ver = (1u);

#ifdef BSP_USED_MODULE_ST7735S

#ifndef MSP_USED_MODULE_SPI
#error "BSP_ST7735S requires MSP_USED_MODULE_SPI"
#endif

static uint8_t gsST7735SInitDone = 0u;

/**
 * @brief   Delay adapter for the vendor initialization script.
 * @param   ms  Delay time in milliseconds.
 */
static void Delay(uint32_t ms)
{
    Delay_ms(ms);
}

#ifdef BSP_ST7735S_GPIO_PIN_MASK_MODE
/**
 * @brief   Set one configured GPIO level.
 * @param   port   GPIO port base.
 * @param   pin    GPIO pin mask.
 * @param   level  0 low, non-zero high.
 */
static void BSP_ST7735S_GPIOSet(GPIO_TypeDef* port, uint32_t pin, uint8_t level)
{
    if (level != 0u)
    {
        GPIO_SetBits(port, pin);
    }
    else
    {
        GPIO_ResetBits(port, pin);
    }
}

/**
 * @brief   Initialize one configured GPIO as push-pull output.
 * @param   port  GPIO port base.
 * @param   pin   GPIO pin mask.
 */
static void BSP_ST7735S_GPIOInit(GPIO_TypeDef* port, uint32_t pin)
{
    MSP_GPIO_Init_Pin(port,
                      pin,
                      GPIO_Mode_OUT,
                      GPIO_OType_PP,
                      GPIO_PuPd_NOPULL,
                      0u);
}
#else
/**
 * @brief   Set one configured GPIO level.
 * @param   port   GPIO port letter.
 * @param   pin    GPIO pin number.
 * @param   level  0 low, non-zero high.
 */
static void BSP_ST7735S_GPIOSet(char port, uint8_t pin, uint8_t level)
{
    GPIO_Module* gpio = MSP_GPIO_GetPortBase(port);
    uint16_t pin_mask = MSP_GPIO_PinMaskFromNum(pin);

    if (level != 0u)
    {
        GPIO_SetBits(gpio, pin_mask);
    }
    else
    {
        GPIO_ResetBits(gpio, pin_mask);
    }
}

/**
 * @brief   Initialize one configured GPIO as push-pull output.
 * @param   port  GPIO port letter.
 * @param   pin   GPIO pin number.
 */
static void BSP_ST7735S_GPIOInit(char port, uint8_t pin)
{
    MSP_GPIO_Init_Pin(MSP_GPIO_GetPortBase(port),
                      MSP_GPIO_PinMaskFromNum(pin),
                      GPIO_MODE_OUTPUT_PP,
                      GPIO_NO_PULL,
                      GPIO_NO_AF);
}
#endif

/**
 * @brief   Set command/data line.
 * @param   level  0 command, non-zero data.
 */
static void BSP_ST7735S_DC(uint8_t level)
{
    BSP_ST7735S_GPIOSet(BSP_ST7735S_DC_PORT, BSP_ST7735S_DC_PIN, level);
}

/**
 * @brief   Set hardware reset line.
 * @param   level  0 reset active, non-zero reset inactive.
 */
static void BSP_ST7735S_RESET(uint8_t level)
{
    BSP_ST7735S_GPIOSet(BSP_ST7735S_RESET_PORT, BSP_ST7735S_RESET_PIN, level);
}

/**
 * @brief   Set backlight line.
 * @param   level  0 off, non-zero on.
 */
static void BSP_ST7735S_BL(uint8_t level)
{
    BSP_ST7735S_GPIOSet(BSP_ST7735S_BL_PORT, BSP_ST7735S_BL_PIN, level);
}

/**
 * @brief   Write one SPI frame with the same CS framing as the last BSP_TFT driver.
 * @param   data  Data buffer.
 * @param   len   Data length.
 * @return  true when the SPI write completed.
 */
static bool BSP_ST7735S_SPIWriteOnly(const uint8_t* data, uint16_t len)
{
#if defined(__HK32L01x__)
    bool result;

    MSP_SPI_CS_Set(BSP_ST7735S_USED_SPI, 0u);
    result = MSP_SPI_WriteOnly(BSP_ST7735S_USED_SPI, data, len, BSP_ST7735S_SPI_TIMEOUT_MS);
    MSP_SPI_CS_Set(BSP_ST7735S_USED_SPI, 1u);

    return result;
#else
    return MSP_SPI_FastWrite(BSP_ST7735S_USED_SPI, data, len, BSP_ST7735S_SPI_TIMEOUT_MS);
#endif
}

/**
 * @brief   Transfer one ST7735S SPI frame without changing D/C.
 * @param   data  Data buffer.
 * @param   len   Data length.
 */
static void BSP_ST7735S_WriteRawBuffer(const uint8_t* data, uint16_t len)
{
    if ((data == NULL) || (len == 0u))
    {
        return;
    }

    (void)BSP_ST7735S_SPIWriteOnly(data, len);
}

void BSP_ST7735S_WriteCmd(uint8_t cmd)
{
    BSP_ST7735S_DC(0u);
    BSP_ST7735S_WriteRawBuffer(&cmd, sizeof(cmd));
}

void BSP_ST7735S_WriteData(uint8_t data)
{
    BSP_ST7735S_DC(1u);
    BSP_ST7735S_WriteRawBuffer(&data, sizeof(data));
}

void BSP_ST7735S_WriteDataBuffer(const uint8_t* data, uint16_t len)
{
    BSP_ST7735S_DC(1u);
    BSP_ST7735S_WriteRawBuffer(data, len);
}

void BSP_ST7735S_WriteColorRepeat(uint16_t color, uint32_t repeat)
{
    uint8_t color_high;
    uint8_t color_low;
#if !defined(__HK32L01x__)
    uint32_t pixel_index;
#endif

    if (repeat == 0u)
    {
        return;
    }

    color_high = (uint8_t)(color >> 8);
    color_low = (uint8_t)color;
    BSP_ST7735S_DC(1u);

#if defined(__HK32L01x__)
    (void)MSP_SPI_FastWriteRepeat2(BSP_ST7735S_USED_SPI,
                                   color_high,
                                   color_low,
                                   repeat,
                                   BSP_ST7735S_SPI_TIMEOUT_MS);
#else
    for (pixel_index = 0u; pixel_index < repeat; pixel_index++)
    {
        BSP_ST7735S_WriteData(color_high);
        BSP_ST7735S_WriteData(color_low);
    }
#endif
}

/**
 * @brief   Hardware reset pulse.
 * @note    The caller applies the post-reset wait required by the initialization script.
 */
static void BSP_ST7735S_Reset(void)
{
    BSP_ST7735S_RESET(0u);
    Delay(20u);
    BSP_ST7735S_RESET(1u);
}

/**
 * @brief   Run the ST7735S initialization sequence from 09801 init code .INI.
 */
static void BSP_ST7735S_RunVendorInitSequence(void)
{
    BSP_ST7735S_Reset();
    Delay(120u);
    BSP_ST7735S_WriteCmd(0xF0u);
    BSP_ST7735S_WriteData(0x01u);
    BSP_ST7735S_WriteCmd(0xF1u);
    BSP_ST7735S_WriteData(0x01u);
    BSP_ST7735S_WriteCmd(0xB0u);
    BSP_ST7735S_WriteData(0x5Eu);
    BSP_ST7735S_WriteCmd(0xB1u);
    BSP_ST7735S_WriteData(0x55u);
    BSP_ST7735S_WriteCmd(0xB2u);
    BSP_ST7735S_WriteData(0x24u);
    BSP_ST7735S_WriteCmd(0xB4u);
    BSP_ST7735S_WriteData(0x87u);
    BSP_ST7735S_WriteCmd(0xB5u);
    BSP_ST7735S_WriteData(0x65u);
    BSP_ST7735S_WriteCmd(0xB6u);
    BSP_ST7735S_WriteData(0x74u);
    BSP_ST7735S_WriteCmd(0xB7u);
    BSP_ST7735S_WriteData(0x51u);
    BSP_ST7735S_WriteCmd(0xBAu);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0xBBu);
    BSP_ST7735S_WriteData(0x08u);
    BSP_ST7735S_WriteCmd(0xBCu);
    BSP_ST7735S_WriteData(0x08u);
    BSP_ST7735S_WriteCmd(0xBDu);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0xC0u);
    BSP_ST7735S_WriteData(0x80u);
    BSP_ST7735S_WriteCmd(0xC1u);
    BSP_ST7735S_WriteData(0x22u);
    BSP_ST7735S_WriteCmd(0xC2u);
    BSP_ST7735S_WriteData(0x4Cu);
    BSP_ST7735S_WriteCmd(0xC3u);
    BSP_ST7735S_WriteData(0x80u);
    BSP_ST7735S_WriteCmd(0xC4u);
    BSP_ST7735S_WriteData(0x08u);
    BSP_ST7735S_WriteCmd(0xC5u);
    BSP_ST7735S_WriteData(0x54u);
    BSP_ST7735S_WriteCmd(0xC6u);
    BSP_ST7735S_WriteData(0xFFu);
    BSP_ST7735S_WriteCmd(0xC7u);
    BSP_ST7735S_WriteData(0x13u);
    BSP_ST7735S_WriteCmd(0xC8u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0xC9u);
    BSP_ST7735S_WriteData(0xA9u);
    BSP_ST7735S_WriteCmd(0xCAu);
    BSP_ST7735S_WriteData(0x41u);
    BSP_ST7735S_WriteCmd(0xCBu);
    BSP_ST7735S_WriteData(0x51u);
    BSP_ST7735S_WriteCmd(0xD0u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0xD1u);
    BSP_ST7735S_WriteData(0x78u);
    BSP_ST7735S_WriteCmd(0xD2u);
    BSP_ST7735S_WriteData(0xF0u);
    BSP_ST7735S_WriteCmd(0xF5u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteData(0xA5u);
    BSP_ST7735S_WriteCmd(0xDDu);
    BSP_ST7735S_WriteData(0x40u);
    BSP_ST7735S_WriteCmd(0xDEu);
    BSP_ST7735S_WriteData(0x40u);
    BSP_ST7735S_WriteCmd(0xF0u);
    BSP_ST7735S_WriteData(0x02u);
    BSP_ST7735S_WriteCmd(0xF1u);
    BSP_ST7735S_WriteData(0x01u);
    BSP_ST7735S_WriteCmd(0xE0u);
    BSP_ST7735S_WriteData(0xF0u);
    BSP_ST7735S_WriteData(0x1Au);
    BSP_ST7735S_WriteData(0x20u);
    BSP_ST7735S_WriteData(0x0Au);
    BSP_ST7735S_WriteData(0x09u);
    BSP_ST7735S_WriteData(0x05u);
    BSP_ST7735S_WriteData(0x42u);
    BSP_ST7735S_WriteData(0x44u);
    BSP_ST7735S_WriteData(0x56u);
    BSP_ST7735S_WriteData(0x18u);
    BSP_ST7735S_WriteData(0x15u);
    BSP_ST7735S_WriteData(0x15u);
    BSP_ST7735S_WriteData(0x34u);
    BSP_ST7735S_WriteData(0x38u);
    BSP_ST7735S_WriteCmd(0xE1u);
    BSP_ST7735S_WriteData(0xF0u);
    BSP_ST7735S_WriteData(0x19u);
    BSP_ST7735S_WriteData(0x1Fu);
    BSP_ST7735S_WriteData(0x09u);
    BSP_ST7735S_WriteData(0x09u);
    BSP_ST7735S_WriteData(0x15u);
    BSP_ST7735S_WriteData(0x41u);
    BSP_ST7735S_WriteData(0x43u);
    BSP_ST7735S_WriteData(0x55u);
    BSP_ST7735S_WriteData(0x37u);
    BSP_ST7735S_WriteData(0x15u);
    BSP_ST7735S_WriteData(0x15u);
    BSP_ST7735S_WriteData(0x34u);
    BSP_ST7735S_WriteData(0x37u);
    BSP_ST7735S_WriteCmd(0xF0u);
    BSP_ST7735S_WriteData(0x10u);
    BSP_ST7735S_WriteCmd(0xF3u);
    BSP_ST7735S_WriteData(0x10u);
    BSP_ST7735S_WriteCmd(0xE0u);
    BSP_ST7735S_WriteData(0x11u);
    BSP_ST7735S_WriteCmd(0xE1u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0xE2u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0xE3u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0xE4u);
    BSP_ST7735S_WriteData(0xE0u);
    BSP_ST7735S_WriteCmd(0xE5u);
    BSP_ST7735S_WriteData(0x06u);
    BSP_ST7735S_WriteCmd(0xE6u);
    BSP_ST7735S_WriteData(0x21u);
    BSP_ST7735S_WriteCmd(0xE7u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0xE8u);
    BSP_ST7735S_WriteData(0x85u);
    BSP_ST7735S_WriteCmd(0xE9u);
    BSP_ST7735S_WriteData(0x81u);
    BSP_ST7735S_WriteCmd(0xEAu);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0xEBu);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0xECu);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0xEDu);
    BSP_ST7735S_WriteData(0x14u);
    BSP_ST7735S_WriteCmd(0xEEu);
    BSP_ST7735S_WriteData(0xFFu);
    BSP_ST7735S_WriteCmd(0xEFu);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0xF8u);
    BSP_ST7735S_WriteData(0xFFu);
    BSP_ST7735S_WriteCmd(0xF9u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0xFAu);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0xFBu);
    BSP_ST7735S_WriteData(0x30u);
    BSP_ST7735S_WriteCmd(0xFCu);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0xFDu);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0xFEu);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0xFFu);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0x60u);
    BSP_ST7735S_WriteData(0x40u);
    BSP_ST7735S_WriteCmd(0x61u);
    BSP_ST7735S_WriteData(0x02u);
    BSP_ST7735S_WriteCmd(0x62u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0x63u);
    BSP_ST7735S_WriteData(0x40u);
    BSP_ST7735S_WriteCmd(0x64u);
    BSP_ST7735S_WriteData(0x08u);
    BSP_ST7735S_WriteCmd(0x65u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0x66u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0x67u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0x68u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0x69u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0x6Au);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0x6Bu);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0x70u);
    BSP_ST7735S_WriteData(0x40u);
    BSP_ST7735S_WriteCmd(0x71u);
    BSP_ST7735S_WriteData(0x01u);
    BSP_ST7735S_WriteCmd(0x72u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0x73u);
    BSP_ST7735S_WriteData(0x40u);
    BSP_ST7735S_WriteCmd(0x74u);
    BSP_ST7735S_WriteData(0x07u);
    BSP_ST7735S_WriteCmd(0x75u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0x76u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0x77u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0x78u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0x79u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0x7Au);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0x7Bu);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0x80u);
    BSP_ST7735S_WriteData(0x48u);
    BSP_ST7735S_WriteCmd(0x81u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0x82u);
    BSP_ST7735S_WriteData(0x0Cu);
    BSP_ST7735S_WriteCmd(0x83u);
    BSP_ST7735S_WriteData(0x01u);
    BSP_ST7735S_WriteCmd(0x84u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0x88u);
    BSP_ST7735S_WriteData(0x48u);
    BSP_ST7735S_WriteCmd(0x89u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0x8Au);
    BSP_ST7735S_WriteData(0x0Eu);
    BSP_ST7735S_WriteCmd(0x8Bu);
    BSP_ST7735S_WriteData(0x01u);
    BSP_ST7735S_WriteCmd(0x8Cu);
    BSP_ST7735S_WriteData(0x02u);
    BSP_ST7735S_WriteCmd(0x8Du);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0x8Eu);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0x8Fu);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0x90u);
    BSP_ST7735S_WriteData(0x48u);
    BSP_ST7735S_WriteCmd(0x91u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0x92u);
    BSP_ST7735S_WriteData(0x10u);
    BSP_ST7735S_WriteCmd(0x93u);
    BSP_ST7735S_WriteData(0x01u);
    BSP_ST7735S_WriteCmd(0x94u);
    BSP_ST7735S_WriteData(0x04u);
    BSP_ST7735S_WriteCmd(0x98u);
    BSP_ST7735S_WriteData(0x48u);
    BSP_ST7735S_WriteCmd(0x99u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0x9Au);
    BSP_ST7735S_WriteData(0x12u);
    BSP_ST7735S_WriteCmd(0x9Bu);
    BSP_ST7735S_WriteData(0x01u);
    BSP_ST7735S_WriteCmd(0x9Cu);
    BSP_ST7735S_WriteData(0x06u);
    BSP_ST7735S_WriteCmd(0x9Du);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0x9Eu);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0x9Fu);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0xA0u);
    BSP_ST7735S_WriteData(0x48u);
    BSP_ST7735S_WriteCmd(0xA1u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0xA2u);
    BSP_ST7735S_WriteData(0x0Bu);
    BSP_ST7735S_WriteCmd(0xA3u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0xA4u);
    BSP_ST7735S_WriteData(0xFFu);
    BSP_ST7735S_WriteCmd(0xA8u);
    BSP_ST7735S_WriteData(0x48u);
    BSP_ST7735S_WriteCmd(0xA9u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0xAAu);
    BSP_ST7735S_WriteData(0x0Du);
    BSP_ST7735S_WriteCmd(0xABu);
    BSP_ST7735S_WriteData(0x01u);
    BSP_ST7735S_WriteCmd(0xACu);
    BSP_ST7735S_WriteData(0x01u);
    BSP_ST7735S_WriteCmd(0xADu);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0xAEu);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0xAFu);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0xB0u);
    BSP_ST7735S_WriteData(0x48u);
    BSP_ST7735S_WriteCmd(0xB1u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0xB2u);
    BSP_ST7735S_WriteData(0x0Fu);
    BSP_ST7735S_WriteCmd(0xB3u);
    BSP_ST7735S_WriteData(0x01u);
    BSP_ST7735S_WriteCmd(0xB4u);
    BSP_ST7735S_WriteData(0x03u);
    BSP_ST7735S_WriteCmd(0xB8u);
    BSP_ST7735S_WriteData(0x48u);
    BSP_ST7735S_WriteCmd(0xB9u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0xBAu);
    BSP_ST7735S_WriteData(0x11u);
    BSP_ST7735S_WriteCmd(0xBBu);
    BSP_ST7735S_WriteData(0x01u);
    BSP_ST7735S_WriteCmd(0xBCu);
    BSP_ST7735S_WriteData(0x05u);
    BSP_ST7735S_WriteCmd(0xBDu);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0xBEu);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0xBFu);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0xC0u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0xC1u);
    BSP_ST7735S_WriteData(0xFFu);
    BSP_ST7735S_WriteCmd(0xC2u);
    BSP_ST7735S_WriteData(0xFFu);
    BSP_ST7735S_WriteCmd(0xC3u);
    BSP_ST7735S_WriteData(0x99u);
    BSP_ST7735S_WriteCmd(0xC4u);
    BSP_ST7735S_WriteData(0x88u);
    BSP_ST7735S_WriteCmd(0xC5u);
    BSP_ST7735S_WriteData(0x11u);
    BSP_ST7735S_WriteCmd(0xC6u);
    BSP_ST7735S_WriteData(0x65u);
    BSP_ST7735S_WriteCmd(0xC7u);
    BSP_ST7735S_WriteData(0x74u);
    BSP_ST7735S_WriteCmd(0xC8u);
    BSP_ST7735S_WriteData(0x47u);
    BSP_ST7735S_WriteCmd(0xC9u);
    BSP_ST7735S_WriteData(0x56u);
    BSP_ST7735S_WriteCmd(0xD0u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0xD1u);
    BSP_ST7735S_WriteData(0xFFu);
    BSP_ST7735S_WriteCmd(0xD2u);
    BSP_ST7735S_WriteData(0xFFu);
    BSP_ST7735S_WriteCmd(0xD3u);
    BSP_ST7735S_WriteData(0x99u);
    BSP_ST7735S_WriteCmd(0xD4u);
    BSP_ST7735S_WriteData(0x88u);
    BSP_ST7735S_WriteCmd(0xD5u);
    BSP_ST7735S_WriteData(0x11u);
    BSP_ST7735S_WriteCmd(0xD6u);
    BSP_ST7735S_WriteData(0x65u);
    BSP_ST7735S_WriteCmd(0xD7u);
    BSP_ST7735S_WriteData(0x74u);
    BSP_ST7735S_WriteCmd(0xD8u);
    BSP_ST7735S_WriteData(0x47u);
    BSP_ST7735S_WriteCmd(0xD9u);
    BSP_ST7735S_WriteData(0x56u);
    BSP_ST7735S_WriteCmd(0xF3u);
    BSP_ST7735S_WriteData(0x01u);
    BSP_ST7735S_WriteCmd(0xF0u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0xF0u);
    BSP_ST7735S_WriteData(0x08u);
    BSP_ST7735S_WriteCmd(0xF2u);
    BSP_ST7735S_WriteData(0x08u);
    BSP_ST7735S_WriteCmd(0x71u);
    BSP_ST7735S_WriteData(0x03u);
    BSP_ST7735S_WriteCmd(0x73u);
    BSP_ST7735S_WriteData(0x30u);
    BSP_ST7735S_WriteCmd(0x76u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0x78u);
    BSP_ST7735S_WriteData(0x33u);
    BSP_ST7735S_WriteCmd(0x79u);
    BSP_ST7735S_WriteData(0x01u);
    BSP_ST7735S_WriteCmd(0x7Bu);
    BSP_ST7735S_WriteData(0xFAu);
    BSP_ST7735S_WriteCmd(0x7Eu);
    BSP_ST7735S_WriteData(0x16u);
    BSP_ST7735S_WriteCmd(0x86u);
    BSP_ST7735S_WriteData(0x55u);
    BSP_ST7735S_WriteCmd(0x89u);
    BSP_ST7735S_WriteData(0x61u);
    BSP_ST7735S_WriteCmd(0x8Au);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0xF0u);
    BSP_ST7735S_WriteData(0x01u);
    BSP_ST7735S_WriteCmd(0xF1u);
    BSP_ST7735S_WriteData(0x01u);
    BSP_ST7735S_WriteCmd(0xA0u);
    BSP_ST7735S_WriteData(0x0Bu);
    BSP_ST7735S_WriteCmd(0xA3u);
    BSP_ST7735S_WriteData(0x2Au);
    BSP_ST7735S_WriteCmd(0xA5u);
    BSP_ST7735S_WriteData(0xC3u);
    Delay(1u);
    BSP_ST7735S_WriteCmd(0xA3u);
    BSP_ST7735S_WriteData(0x2Bu);
    BSP_ST7735S_WriteCmd(0xA5u);
    BSP_ST7735S_WriteData(0xC3u);
    Delay(1u);
    BSP_ST7735S_WriteCmd(0xA3u);
    BSP_ST7735S_WriteData(0x2Cu);
    BSP_ST7735S_WriteCmd(0xA5u);
    BSP_ST7735S_WriteData(0xC3u);
    Delay(1u);
    BSP_ST7735S_WriteCmd(0xA3u);
    BSP_ST7735S_WriteData(0x2Du);
    BSP_ST7735S_WriteCmd(0xA5u);
    BSP_ST7735S_WriteData(0xC3u);
    Delay(1u);
    BSP_ST7735S_WriteCmd(0xA3u);
    BSP_ST7735S_WriteData(0x2Eu);
    BSP_ST7735S_WriteCmd(0xA5u);
    BSP_ST7735S_WriteData(0xC3u);
    Delay(1u);
    BSP_ST7735S_WriteCmd(0xA3u);
    BSP_ST7735S_WriteData(0x2Fu);
    BSP_ST7735S_WriteCmd(0xA5u);
    BSP_ST7735S_WriteData(0xC3u);
    Delay(1u);
    BSP_ST7735S_WriteCmd(0xA3u);
    BSP_ST7735S_WriteData(0x30u);
    BSP_ST7735S_WriteCmd(0xA5u);
    BSP_ST7735S_WriteData(0xC3u);
    Delay(1u);
    BSP_ST7735S_WriteCmd(0xA3u);
    BSP_ST7735S_WriteData(0x31u);
    BSP_ST7735S_WriteCmd(0xA5u);
    BSP_ST7735S_WriteData(0xC3u);
    Delay(1u);
    BSP_ST7735S_WriteCmd(0xA3u);
    BSP_ST7735S_WriteData(0x32u);
    BSP_ST7735S_WriteCmd(0xA5u);
    BSP_ST7735S_WriteData(0xC3u);
    Delay(1u);
    BSP_ST7735S_WriteCmd(0xA3u);
    BSP_ST7735S_WriteData(0x33u);
    BSP_ST7735S_WriteCmd(0xA5u);
    BSP_ST7735S_WriteData(0xC3u);
    Delay(1u);
    BSP_ST7735S_WriteCmd(0xA0u);
    BSP_ST7735S_WriteData(0x09u);
    BSP_ST7735S_WriteCmd(0xF0u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0xF1u);
    BSP_ST7735S_WriteData(0x10u);
    BSP_ST7735S_WriteCmd(0xF2u);
    BSP_ST7735S_WriteData(0x84u);
    BSP_ST7735S_WriteCmd(0xF3u);
    BSP_ST7735S_WriteData(0x01u);
    BSP_ST7735S_WriteCmd(0x35u);
    BSP_ST7735S_WriteData(0x00u);
    BSP_ST7735S_WriteCmd(0x21u);
    BSP_ST7735S_WriteCmd(0x11u);
    Delay(120u);
    BSP_ST7735S_WriteCmd(0x29u);
}

/**
 * @brief   Configure the controller interface used by drawing APIs.
 * @note    The vendor INI sequence is kept byte-for-byte in BSP_ST7735S_RunVendorInitSequence().
 */
static void BSP_ST7735S_ConfigDrawMode(void)
{
    BSP_ST7735S_WriteCmd(BSP_ST7735S_CMD_MADCTL);
    BSP_ST7735S_WriteData(BSP_ST7735S_MADCTL);
    BSP_ST7735S_WriteCmd(BSP_ST7735S_CMD_COLMOD);
    BSP_ST7735S_WriteData(BSP_ST7735S_PIXEL_FORMAT);
}

void BSP_ST7735S_Init(void)
{
    MSP_SPI_Init(BSP_ST7735S_USED_SPI);
    BSP_ST7735S_GPIOInit(BSP_ST7735S_DC_PORT, BSP_ST7735S_DC_PIN);
    BSP_ST7735S_GPIOInit(BSP_ST7735S_RESET_PORT, BSP_ST7735S_RESET_PIN);
    BSP_ST7735S_GPIOInit(BSP_ST7735S_BL_PORT, BSP_ST7735S_BL_PIN);

    BSP_ST7735S_DC(1u);
    BSP_ST7735S_BL(1u);
#if defined(__HK32L01x__)
    MSP_SPI_CS_Set(BSP_ST7735S_USED_SPI, 1u);
#endif
    BSP_ST7735S_RunVendorInitSequence();
    BSP_ST7735S_ConfigDrawMode();
    gsST7735SInitDone = 1u;
}

uint8_t BSP_ST7735S_IsReady(void)
{
    return gsST7735SInitDone;
}

void BSP_ST7735S_SetWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    uint16_t x_start;
    uint16_t x_end;
    uint16_t y_start;
    uint16_t y_end;

    if ((x0 >= BSP_ST7735S_WIDTH) || (y0 >= BSP_ST7735S_HEIGHT))
    {
        return;
    }

    if (x1 >= BSP_ST7735S_WIDTH)
    {
        x1 = BSP_ST7735S_WIDTH - 1u;
    }

    if (y1 >= BSP_ST7735S_HEIGHT)
    {
        y1 = BSP_ST7735S_HEIGHT - 1u;
    }

    if ((x1 < x0) || (y1 < y0))
    {
        return;
    }

    x_start = x0 + BSP_ST7735S_X_OFFSET;
    x_end = x1 + BSP_ST7735S_X_OFFSET;
    y_start = y0 + BSP_ST7735S_Y_OFFSET;
    y_end = y1 + BSP_ST7735S_Y_OFFSET;

    BSP_ST7735S_WriteCmd(BSP_ST7735S_CMD_CASET);
    BSP_ST7735S_WriteData((uint8_t)(x_start >> 8));
    BSP_ST7735S_WriteData((uint8_t)x_start);
    BSP_ST7735S_WriteData((uint8_t)(x_end >> 8));
    BSP_ST7735S_WriteData((uint8_t)x_end);

    BSP_ST7735S_WriteCmd(BSP_ST7735S_CMD_RASET);
    BSP_ST7735S_WriteData((uint8_t)(y_start >> 8));
    BSP_ST7735S_WriteData((uint8_t)y_start);
    BSP_ST7735S_WriteData((uint8_t)(y_end >> 8));
    BSP_ST7735S_WriteData((uint8_t)y_end);

    BSP_ST7735S_WriteCmd(BSP_ST7735S_CMD_RAMWR);
}

void BSP_ST7735S_FillColor(uint16_t color)
{
    uint32_t pixel_count;

    if (gsST7735SInitDone == 0u)
    {
        return;
    }

    BSP_ST7735S_SetWindow(0u, 0u, BSP_ST7735S_WIDTH - 1u, BSP_ST7735S_HEIGHT - 1u);
    pixel_count = (uint32_t)BSP_ST7735S_WIDTH * (uint32_t)BSP_ST7735S_HEIGHT;
    BSP_ST7735S_WriteColorRepeat(color, pixel_count);
}

#ifdef BSP_ST7735S_TEST_ENABLE
/**
 * @brief   Run the three-color full-screen refresh demo.
 */
void BSP_ST7735S_TestProcess(void)
{
    static uint8_t state = 0u;
    static uint8_t first_run = 1u;
    static uint32_t last_tick = 0u;
    uint32_t now_tick;

    if (gsST7735SInitDone == 0u)
    {
        return;
    }

    now_tick = sys_gettick();
    if ((first_run == 0u) && ((uint32_t)(now_tick - last_tick) < BSP_ST7735S_TEST_COLOR_PERIOD_MS))
    {
        return;
    }

    if (state == 0u)
    {
        BSP_ST7735S_FillColor(BSP_ST7735S_COLOR_RED);
        state = 1u;
    }
    else if (state == 1u)
    {
        BSP_ST7735S_FillColor(BSP_ST7735S_COLOR_GREEN);
        state = 2u;
    }
    else
    {
        BSP_ST7735S_FillColor(BSP_ST7735S_COLOR_BLUE);
        state = 0u;
    }

    first_run = 0u;
    last_tick = now_tick;
}
#endif

#endif
