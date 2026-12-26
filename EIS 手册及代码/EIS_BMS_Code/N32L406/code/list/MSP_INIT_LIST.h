/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            MSP_INIT_LIST.h
 * @brief           None.
 * @details         no details
 * @attention       no attention
 * @author          zhuyongjun@depower.com.cn
 * @version         V2.00
 * @date            2024-11-23
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
 
#ifndef __MSP_INIT_LIST_H__
#define __MSP_INIT_LIST_H__

#include "n32l40x.h"
#include "n32l40x_conf.h"
#include "MSP_DEF.h"

/**
 * @brief Map V3 generic GPIO names to the N32L406 standard peripheral library names.
 */
#ifndef GPIO_MODE_INPUT
#define GPIO_MODE_INPUT     GPIO_Mode_Input
#define GPIO_MODE_OUTPUT_PP GPIO_Mode_Out_PP
#define GPIO_MODE_OUTPUT_OD GPIO_Mode_Out_OD
#define GPIO_MODE_AF_PP     GPIO_Mode_AF_PP
#define GPIO_MODE_AF_OD     GPIO_Mode_AF_OD
#define GPIO_MODE_ANALOG    GPIO_Mode_Analog
#define GPIO_PULL_UP        GPIO_Pull_Up
#define GPIO_PULL_DOWN      GPIO_Pull_Down
#define GPIO_NO_PULL        GPIO_No_Pull
#endif

#ifndef GPIO_NO_AF
#define GPIO_NO_AF          ((uint8_t)0x0FU)
#endif

#ifndef GPIO_AF0
#define GPIO_AF0            ((uint8_t)0x00U)
#endif
#ifndef GPIO_AF1
#define GPIO_AF1            ((uint8_t)0x01U)
#endif
#ifndef GPIO_AF2
#define GPIO_AF2            ((uint8_t)0x02U)
#endif
#ifndef GPIO_AF3
#define GPIO_AF3            ((uint8_t)0x03U)
#endif
#ifndef GPIO_AF4
#define GPIO_AF4            ((uint8_t)0x04U)
#endif
#ifndef GPIO_AF5
#define GPIO_AF5            ((uint8_t)0x05U)
#endif
#ifndef GPIO_AF6
#define GPIO_AF6            ((uint8_t)0x06U)
#endif
#ifndef GPIO_AF7
#define GPIO_AF7            ((uint8_t)0x07U)
#endif
#ifndef GPIO_AF8
#define GPIO_AF8            ((uint8_t)0x08U)
#endif
#ifndef GPIO_AF9
#define GPIO_AF9            ((uint8_t)0x09U)
#endif

#include "MSP_TYPE.h"
#include <stddef.h>
#include "fsmkernel.h"

typedef enum
{
    eMSP_GPIO_AFE_TSON = 0,
    eMSP_GPIO_NTC_EN1,
    eMSP_GPIO_CAP_SW,
    eMSP_GPIO_EN_RECHG,
    eMSP_GPIO_MCU_DSG,
    eMSP_GPIO_MCU_CHG,
    eMSP_GPIO_HW_OT2_DET,
    eMSP_GPIO_ACT,
    eMSP_GPIO_KEY_DET,
    eMSP_GPIO_SPI_FLASH_WP,
    eMSP_GPIO_MAX = eMSP_GPIO_SPI_FLASH_WP + 1,
}eMSP_GPIO_ENUM;// UG - USER GPIO

typedef enum
{
    eMSP_INT_SHORT_OC = 0,
    eMSP_INT_ACT,
    eMSP_INT_KEY_DET,
    eMSP_INT_MAX = eMSP_INT_KEY_DET + 1,
}eMSP_INT_ENUM;// UI - USER INT

#ifdef MSP_USED_MODULE_PWM
typedef enum
{
    eMSP_PWM_PUMP = 0,
    eMSP_PWM_DIRTY,
    eMSP_PWM_BRUSH4,
    eMSP_PWM_BRUSH3,
    eMSP_PWM_MOTOR,
    eMSP_PWM_ADTRIG,
    eMSP_PWM_LED1 = eMSP_PWM_PUMP,
    eMSP_PWM_LED2 = eMSP_PWM_DIRTY,
    eMSP_PWM_LED3 = eMSP_PWM_BRUSH4,
    eMSP_PWM_Max = eMSP_PWM_ADTRIG + 1,
}eMSP_PWM_ENUM;
#endif

#ifdef MSP_USED_MODULE_ADC
typedef enum
{
    eMSP_ADC_NTC1_DR19 = 0,
    eMSP_ADC_NTC2_DR19,
    eMSP_ADC_CURRENT_PB1_DR19,
    eMSP_ADC_NTC1 = eMSP_ADC_NTC1_DR19,
    eMSP_ADC_NTC2 = eMSP_ADC_NTC2_DR19,
    eMSP_ADC_Max = eMSP_ADC_CURRENT_PB1_DR19 + 1,
}eMSP_ADC_ENUM;
#endif

#ifdef MSP_USED_MODULE_UART
typedef enum
{
    eMSP_UART_COMM = 0,
    eMSP_UART_4G,
    eMSP_UART_ONEWIRE,
    eMSP_UART_DEBUG = eMSP_UART_COMM,
    eMSP_UART_AUX = eMSP_UART_ONEWIRE,
    eMSP_UART_MAX = eMSP_UART_ONEWIRE + 1,
}eMSP_UART_ENUM;
#endif

#ifdef MSP_USED_MODULE_MI2C
typedef enum 
{ 
    eMSP_MI2C_SPK = 0,
    eMSP_MI2C_OZ,
    eMSP_MI2C_TEST = eMSP_MI2C_SPK,
    eMSP_MI2C_Max = eMSP_MI2C_OZ + 1,
} eMSP_MI2C_ENUM;
extern const tMSP_MI2C_LIST cgMSPMI2CList[eMSP_MI2C_Max];
#endif
#ifdef MSP_USED_MODULE_SI2C
typedef enum 
{ 
    eMSP_SI2C_COMM = 0,
    eMSP_SI2C_Max 
} eMSP_SI2C_ENUM;
extern const tMSP_SI2C_LIST cgMSPSI2CList[eMSP_SI2C_Max];
#endif

#ifdef MSP_USED_MODULE_SPI
typedef enum
{
    eMSP_SPI_AFE = 0,
    eMSP_SPI_FLASH,
    eMSP_SPI_EXFLASH = eMSP_SPI_FLASH,
    eMSP_SPI_Max = eMSP_SPI_FLASH + 1,
}eMSP_SPI_ENUM;
#endif

#ifdef MSP_USED_MODULE_GPIO
extern const tMSP_GPIO_LIST cgMSPGPIOList[eMSP_GPIO_MAX];
#endif
#ifdef MSP_USED_MODULE_INT
extern const tMSP_INT_LIST cgMSPINTList[eMSP_INT_MAX];
#endif
#ifdef MSP_USED_MODULE_PWM
extern const tMSP_PWM_LIST cgMSPPWMList[eMSP_PWM_Max];
#endif
#ifdef MSP_USED_MODULE_ADC
extern const tMSP_ADC_LIST cgMSPADCList[eMSP_ADC_Max];
#endif
#ifdef MSP_USED_MODULE_UART
extern const tMSP_UART_LIST cgMSPUARTList[eMSP_UART_MAX];
#endif
#ifdef MSP_USED_MODULE_SPI
extern const tMSP_SPI_LIST cgMSPSPIList[eMSP_SPI_Max];
#endif

#endif
