/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            MSP_GPIO.h
 * @brief           None.
 * @details         no details
 * @attention       no attention
 * @author          zhuyongjun@depower.com.cn
 * @version         V2.00
 * @date            2024-11-23
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#ifndef _MSP_GPIO_H_
#define _MSP_GPIO_H_

#include "MSP_DEF.h"
#include "MSP_INIT_LIST.h"
#ifdef MSP_USED_MODULE_GPIO

/*******************************************************************************************************************
 * @brief      MSP_GPIO_SetOUTPUT
 * @attention  用户GPIO改为输出模式.
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern void MSP_GPIO_SetOUTPUT(eMSP_GPIO_ENUM UserGPIO);

/*******************************************************************************************************************
 * @brief      MSP_GPIO_SetINPUT
 * @attention  用户GPIO改为输入模式.
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern void MSP_GPIO_SetINPUT(eMSP_GPIO_ENUM UserGPIO);

/*******************************************************************************************************************
 * @brief      MSP_GPIO_Write
 * @attention  用户GPIO写操作接口.
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern void MSP_GPIO_Write(eMSP_GPIO_ENUM UserGPIO, uint8_t level);

/*******************************************************************************************************************
 * @brief      MSP_GPIO_Toggle
 * @attention  用户GPIO翻转操作接口.
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern void MSP_GPIO_Toggle(eMSP_GPIO_ENUM UserGPIO);

/*******************************************************************************************************************
 * @brief      MSP_GPIO_Read
 * @attention  用户GPIO读操作接口.
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern uint8_t MSP_GPIO_Read(eMSP_GPIO_ENUM UserGPIO);

/*******************************************************************************************************************
 * @brief      MSP_GPIO_Init
 * @attention  用户GPIO运行初始化接口.
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern void MSP_GPIO_Init(eMSP_GPIO_ENUM UserGPIO);

/*******************************************************************************************************************
 * @brief      MSP_GPIO_DeInit
 * @attention  用户GPIO反初始化接口,统一配置为Analog模式.
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern void MSP_GPIO_DeInit(eMSP_GPIO_ENUM UserGPIO);

/*******************************************************************************************************************
 * @brief      MSP_GPIO_Init_Pin
 * @attention  通用GPIO初始化接口(兼容旧接口). 通过GPIO_Module*和GPIO_PIN_X配置.
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern void MSP_GPIO_Init_Pin(GPIO_Module* GPIOx, uint32_t Pin, uint32_t Mode, uint32_t Pull, uint32_t Alternate);

/*******************************************************************************************************************
 * @brief      MSP_GPIO_InitPort
 * @attention  通用GPIO初始化接口(推荐). 通过ASCII端口号和数字引脚号配置. AF默认为GPIO_NO_AF.
 * @param      port: 目标GPIO端口 ('A','B','C','F')
 * @param      pin: 目标GPIO引脚 (0~15)
 * @param      mode: 工作模式 (如 GPIO_MODE_OUTPUT_PP)
 * @param      pull: 上下拉配置 (如 GPIO_PULL_UP)
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern void MSP_GPIO_InitPort(char port, uint8_t pin, uint32_t mode, uint32_t pull);

/*******************************************************************************************************************
 * @brief      MSP_GPIO_GetPortBase
 * @attention  通过ASCII端口号获取GPIO基地址,供外部模块直接寄存器操作.
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern GPIO_Module* MSP_GPIO_GetPortBase(char port);

/*******************************************************************************************************************
 * @brief      MSP_GPIO_PinMaskFromNum
 * @attention  通过数字引脚号获取SDK位掩码(GPIO_PIN_X).
 * @param      pin: 目标GPIO引脚 (0~15)
 * @return     GPIO位掩码, 无效输入返回0.
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern uint16_t MSP_GPIO_PinMaskFromNum(uint8_t pin);

#endif
#endif
