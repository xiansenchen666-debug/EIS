/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            MSP_MI2C.h
 * @brief           I2C 主机轮询模式 — 阻塞读写, 内置总线复位/看门狗/错误计数
 * @attention       不依赖 RT-Thread, 不依赖中断.
 *                  寄存器地址宽度通过调用不同函数区分: Write/Read = 8bit, Write16/Read16 = 16bit.
 * @author          zhuyongjun@depower.com.cn
 * @version         V4.00
 * @date            2024-11-23
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
#ifndef _MSP_MI2C_H_
#define _MSP_MI2C_H_

#include "MSP_DEF.h"
#include "MSP_INIT_LIST.h"

#ifdef MSP_USED_MODULE_MI2C

/** I2C 主机操作结果 */
typedef enum {
    MI2C_OK           = 0,  /**< 操作成功 */
    MI2C_ERR_TIMEOUT,        /**< 超时 */
    MI2C_ERR_NACK,           /**< 设备无应答 (NACK) */
    MI2C_ERR_BUSY,           /**< 总线忙 */
    MI2C_ERR_RESET,          /**< 正在复位中 */
} eMI2C_Result;

/**
 * @brief  初始化 I2C 主机
 * @param  bus  总线枚举号 (eMSP_MI2C_ENUM)
 * @note   执行总线复位(9个SCL脉冲) + 硬件初始化, 无中断.
 */
void MSP_MI2C_Init(eMSP_MI2C_ENUM bus);

/**
 * @brief  反初始化 I2C 主机
 * @param  bus  总线枚举号
 * @note   I2C 外设去初始化, GPIO 置为模拟模式.
 */
void MSP_MI2C_DeInit(eMSP_MI2C_ENUM bus);

/**
 * @brief  写数据到 8bit 寄存器地址的设备
 * @param  bus   总线枚举号
 * @param  dev   7bit 设备地址
 * @param  reg   8bit 寄存器地址
 * @param  data  待写数据指针
 * @param  len   数据字节数
 * @return MI2C_OK 成功, 其他值表示失败
 * @note   内部重试 3 次. 阻塞执行, 超时约 2+5+200ms.
 */
eMI2C_Result MSP_MI2C_Write(eMSP_MI2C_ENUM bus, uint8_t dev, uint8_t reg, const uint8_t *data, uint8_t len);

/**
 * @brief  从 8bit 寄存器地址的设备读数据
 * @param  bus   总线枚举号
 * @param  dev   7bit 设备地址
 * @param  reg   8bit 寄存器地址
 * @param  data  接收缓冲区指针
 * @param  len   数据字节数
 * @return MI2C_OK 成功, 其他值表示失败
 */
eMI2C_Result MSP_MI2C_Read (eMSP_MI2C_ENUM bus, uint8_t dev, uint8_t reg, uint8_t *data, uint8_t len);

/**
 * @brief  写数据到 16bit 寄存器地址的设备
 * @param  bus   总线枚举号
 * @param  dev   7bit 设备地址
 * @param  reg   16bit 寄存器地址
 * @param  data  待写数据指针
 * @param  len   数据字节数
 * @return MI2C_OK 成功, 其他值表示失败
 */
eMI2C_Result MSP_MI2C_Write16(eMSP_MI2C_ENUM bus, uint8_t dev, uint16_t reg, const uint8_t *data, uint8_t len);

/**
 * @brief  从 16bit 寄存器地址的设备读数据
 * @param  bus   总线枚举号
 * @param  dev   7bit 设备地址
 * @param  reg   16bit 寄存器地址
 * @param  data  接收缓冲区指针
 * @param  len   数据字节数
 * @return MI2C_OK 成功, 其他值表示失败
 */
eMI2C_Result MSP_MI2C_Read16 (eMSP_MI2C_ENUM bus, uint8_t dev, uint16_t reg, uint8_t *data, uint8_t len);

/**
 * @brief  I2C 主机定时处理 — 遍历所有通道
 * @note   应用层需定时调用 (如每 10ms), 自动遍历所有已配置通道:
 *         不忙时喂狗; 连续 MI2C_MAX_ERR_CNT 次失败触发总线复位.
 */
void MSP_MI2C_Process(void);

#endif
#endif
