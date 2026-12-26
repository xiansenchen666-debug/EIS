/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            MSP_GPIO.c
 * @brief           None.
 * @details         no details
 * @attention       V3.00 — N32L406 V3平台ASCII端口换算, 数字引脚号, 统一DeInit为Analog.
 * @author          zhuyongjun@depower.com.cn
 * @version         V2.10
 * @date            2025-05-06
 * @copyright       DE.POWER
 * *****************************************************************************************************************/


#include "MSP_INIT_LIST.h"

#define DBG_LEVEL DBG_INFO
#define DBG_SECTION_NAME  "GPIO"
#include <rtdbg.h>

const uint8_t gMspGPIO_Ver = (2); /**< @brief 模块版本号 */

#ifdef MSP_USED_MODULE_GPIO

/* ==================================================================================================================
 * 内部辅助函数 — ASCII端口号 → SDK硬件参数换算
 * N32L406可用端口: GPIOA, GPIOB, GPIOC, GPIOD
 * ================================================================================================================== */

GPIO_Module* MSP_GPIO_GetPortBase(char port)
{
    switch (port)
    {
        case 'A':
            return GPIOA;
        case 'B':
            return GPIOB;
        case 'C':
            return GPIOC;
        case 'D':
            return GPIOD;
        default:
            return GPIOA;
    }
}

uint16_t MSP_GPIO_PinMaskFromNum(uint8_t pin)
{
    if (pin > 15u)
    {
        return 0u;
    }
    return (uint16_t)(1u << pin);
}

static uint32_t GetRccPeriph(char port)
{
    switch (port)
    {
        case 'A':
            return RCC_APB2_PERIPH_GPIOA;
        case 'B':
            return RCC_APB2_PERIPH_GPIOB;
        case 'C':
            return RCC_APB2_PERIPH_GPIOC;
        case 'D':
            return RCC_APB2_PERIPH_GPIOD;
        default:
            return RCC_APB2_PERIPH_GPIOA;
    }
}

/* ==================================================================================================================
 * 通用GPIO初始化接口(推荐) — 外部模块直接调用,所有参数通过函数参数输入
 * ================================================================================================================== */

/*******************************************************************************************************************
 * @brief      MSP_GPIO_InitPort
 * @attention  通过ASCII端口号和数字引脚号初始化GPIO. AF默认为GPIO_NO_AF.
 * @param      port: 目标GPIO端口 ('A','B','C','F')
 * @param      pin:  目标GPIO引脚 (0~15, 内部换算为GPIO_PIN_X = 1<<pin)
 * @param      mode: 工作模式 (GPIO_MODE_OUTPUT_PP等)
 * @param      pull: 上下拉配置 (GPIO_PULL_UP, GPIO_NO_PULL等)
 * @author     zhuyongjun
 *******************************************************************************************************************/
void MSP_GPIO_InitPort(char port, uint8_t pin, uint32_t mode, uint32_t pull)
{
    GPIO_InitType GPIO_InitStructure;
    GPIO_InitStruct(&GPIO_InitStructure);

    RCC_EnableAPB2PeriphClk(GetRccPeriph(port), ENABLE);

    GPIO_InitStructure.Pin            = MSP_GPIO_PinMaskFromNum(pin);
    GPIO_InitStructure.GPIO_Current   = GPIO_DC_2mA;
    GPIO_InitStructure.GPIO_Slew_Rate = GPIO_Slew_Rate_Low;
    GPIO_InitStructure.GPIO_Mode      = mode;
    GPIO_InitStructure.GPIO_Pull      = pull;
    GPIO_InitStructure.GPIO_Alternate = GPIO_NO_AF;

    GPIO_InitPeripheral(MSP_GPIO_GetPortBase(port), &GPIO_InitStructure);
}

/* ==================================================================================================================
 * 兼容旧接口 — 通过GPIO_Module*和GPIO_PIN_X配置,内部换算后调用MSP_GPIO_InitPort
 * ================================================================================================================== */

/*******************************************************************************************************************
 * @brief      MSP_GPIO_Init_Pin
 * @attention  旧接口,保持兼容. 通过GPIO_Module*和GPIO_PIN_X宏初始化,支持AF配置.
 * @param      GPIOx: 目标GPIO端口 (如 GPIOA, GPIOB等)
 * @param      Pin: 目标GPIO引脚 (如 GPIO_PIN_0)
 * @param      Mode: 工作模式
 * @param      Pull: 上下拉配置
 * @param      Alternate: 复用功能
 * @author     zhuyongjun
 *******************************************************************************************************************/
void MSP_GPIO_Init_Pin(GPIO_Module* GPIOx, uint32_t Pin, uint32_t Mode, uint32_t Pull, uint32_t Alternate)
{
    GPIO_InitType GPIO_InitStructure;
    GPIO_InitStruct(&GPIO_InitStructure);

    if (GPIOx == GPIOA)      RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOA, ENABLE);
    else if (GPIOx == GPIOB) RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOB, ENABLE);
    else if (GPIOx == GPIOC) RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOC, ENABLE);
    else if (GPIOx == GPIOD) RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOD, ENABLE);
    else                     RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOA, ENABLE);

    GPIO_InitStructure.Pin            = Pin;
    GPIO_InitStructure.GPIO_Current   = GPIO_DC_2mA;
    GPIO_InitStructure.GPIO_Slew_Rate = GPIO_Slew_Rate_Low;
    GPIO_InitStructure.GPIO_Mode      = Mode;
    GPIO_InitStructure.GPIO_Pull      = Pull;
    GPIO_InitStructure.GPIO_Alternate = Alternate;

    GPIO_InitPeripheral(GPIOx, &GPIO_InitStructure);
}

/* ==================================================================================================================
 * 用户GPIO运行时操作接口 — 通过eMSP_GPIO_ENUM索引cgMSPGPIOList[]
 * ================================================================================================================== */

/*******************************************************************************************************************
 * @brief      MSP_GPIO_SetOUTPUT
 * @attention  用户GPIO改为输出模式.
 * @author     zhuyongjun
 *******************************************************************************************************************/
void MSP_GPIO_SetOUTPUT(eMSP_GPIO_ENUM UserGPIO)
{
    GPIO_Module* GPIOx = MSP_GPIO_GetPortBase(cgMSPGPIOList[UserGPIO].Port);
    uint32_t shift = (uint32_t)cgMSPGPIOList[UserGPIO].Pin << 1;
    GPIOx->PMODE = (GPIOx->PMODE & ~(0x00000003ul << shift)) | (0x00000001ul << shift);
}

/*******************************************************************************************************************
 * @brief      MSP_GPIO_SetINPUT
 * @attention  用户GPIO改为输入模式.
 * @author     zhuyongjun
 *******************************************************************************************************************/
void MSP_GPIO_SetINPUT(eMSP_GPIO_ENUM UserGPIO)
{
    GPIO_Module* GPIOx = MSP_GPIO_GetPortBase(cgMSPGPIOList[UserGPIO].Port);
    uint32_t shift = (uint32_t)cgMSPGPIOList[UserGPIO].Pin << 1;
    GPIOx->PMODE = (GPIOx->PMODE & ~(0x00000003ul << shift));
}

/*******************************************************************************************************************
 * @brief      MSP_GPIO_Write
 * @attention  用户GPIO写操作接口.
 * @author     zhuyongjun
 *******************************************************************************************************************/
void MSP_GPIO_Write(eMSP_GPIO_ENUM UserGPIO, uint8_t level)
{
    GPIO_WriteBit(MSP_GPIO_GetPortBase(cgMSPGPIOList[UserGPIO].Port), MSP_GPIO_PinMaskFromNum(cgMSPGPIOList[UserGPIO].Pin), level);
}

/*******************************************************************************************************************
 * @brief      MSP_GPIO_Toggle
 * @attention  用户GPIO翻转操作接口.
 * @author     zhuyongjun
 *******************************************************************************************************************/
void MSP_GPIO_Toggle(eMSP_GPIO_ENUM UserGPIO)
{
    GPIO_Module* GPIOx = MSP_GPIO_GetPortBase(cgMSPGPIOList[UserGPIO].Port);
    uint16_t pinMask = MSP_GPIO_PinMaskFromNum(cgMSPGPIOList[UserGPIO].Pin);

    GPIO_WriteBit(GPIOx, pinMask, (GPIO_ReadOutputDataBit(GPIOx, pinMask) == RESET) ? Bit_SET : Bit_RESET);
}

/*******************************************************************************************************************
 * @brief      MSP_GPIO_Read
 * @attention  用户GPIO读操作接口. 输出模式读输出锁存,输入模式读输入电平.
 * @author     zhuyongjun
 *******************************************************************************************************************/
uint8_t MSP_GPIO_Read(eMSP_GPIO_ENUM UserGPIO)
{
    if (cgMSPGPIOList[UserGPIO].Mode == GPIO_Mode_Out_PP)
    {
        return GPIO_ReadOutputDataBit(MSP_GPIO_GetPortBase(cgMSPGPIOList[UserGPIO].Port), MSP_GPIO_PinMaskFromNum(cgMSPGPIOList[UserGPIO].Pin));
    }
    else
    {
        return GPIO_ReadInputDataBit(MSP_GPIO_GetPortBase(cgMSPGPIOList[UserGPIO].Port), MSP_GPIO_PinMaskFromNum(cgMSPGPIOList[UserGPIO].Pin));
    }
}

/*******************************************************************************************************************
 * @brief      MSP_GPIO_Init
 * @attention  用户GPIO运行初始化接口,从cgMSPGPIOList[]读取配置.
 * @author     zhuyongjun
 *******************************************************************************************************************/
void MSP_GPIO_Init(eMSP_GPIO_ENUM UserGPIO)
{
    const tMSP_GPIO_LIST *p = &cgMSPGPIOList[UserGPIO];

    /* Preload the output latch before enabling output mode to avoid a
     * transient level opposite to DefLevel during initialization. */
    RCC_EnableAPB2PeriphClk(GetRccPeriph(p->Port), ENABLE);
    GPIO_WriteBit(MSP_GPIO_GetPortBase(p->Port), MSP_GPIO_PinMaskFromNum(p->Pin), p->DefLevel);
    MSP_GPIO_InitPort(p->Port, p->Pin, p->Mode, p->Pull);
}

/*******************************************************************************************************************
 * @brief      MSP_GPIO_DeInit
 * @attention  用户GPIO反初始化接口,统一配置为Analog模式(最低功耗).
 * @author     zhuyongjun
 *******************************************************************************************************************/
void MSP_GPIO_DeInit(eMSP_GPIO_ENUM UserGPIO)
{
    MSP_GPIO_InitPort(cgMSPGPIOList[UserGPIO].Port, cgMSPGPIOList[UserGPIO].Pin, GPIO_Mode_Analog, GPIO_No_Pull);
}

#endif
