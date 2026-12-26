/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            MSP_SI2C.h
 * @brief           I2C 从机中断模式
 * @attention       SI2C 是独立模块, 与 MI2C(主机轮询) 完全解耦.
 * @author          zhuyongjun@depower.com.cn
 * @version         V3.00
 * @date            2024-11-23
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
#ifndef _MSP_SI2C_H_
#define _MSP_SI2C_H_

#include "MSP_DEF.h"
#include "MSP_INIT_LIST.h"

#ifdef MSP_USED_MODULE_SI2C

/**
 * @brief  I2C 从机接收完成回调.
 * @param  bus       从机枚举号
 * @param  user_ctx  用户上下文
 * @note   在 EV 中断上下文触发, 回调内禁止阻塞和执行硬件通信.
 */
typedef void (*tMSP_SI2C_RxDoneHook_t)(eMSP_SI2C_ENUM bus, void* user_ctx);

/**
 * @brief  I2C 从机读前填充回调.
 * @param  bus       从机枚举号
 * @param  user_ctx  用户上下文
 * @note   在主机读地址匹配后触发, 用于填充 TX buffer.
 */
typedef void (*tMSP_SI2C_TxPrepareHook_t)(eMSP_SI2C_ENUM bus, void* user_ctx);

/**
 * @brief  注册 I2C 从机协议回调.
 * @param  bus           从机枚举号
 * @param  rx_done       主机写入 STOP 后回调, 可为 NULL
 * @param  tx_prepare    主机读取首字节前回调, 可为 NULL
 * @param  user_ctx      用户上下文
 */
void MSP_SI2C_RegisterHook(eMSP_SI2C_ENUM bus,
                           tMSP_SI2C_RxDoneHook_t rx_done,
                           tMSP_SI2C_TxPrepareHook_t tx_prepare,
                           void* user_ctx);

/**
 * @brief  设置 I2C 从机地址.
 * @param  bus   从机枚举号
 * @param  addr  SDK OwnAddr1 格式地址, 通常为 8bit 写地址
 * @note   建议在 MSP_SI2C_Init() 前调用.
 */
void MSP_SI2C_SetSlaveAddr(eMSP_SI2C_ENUM bus, uint8_t addr);

/**
 * @brief  初始化 I2C 从机
 * @param  bus  从机枚举号 (eMSP_SI2C_ENUM)
 * @note   配置 RCC/GPIO/I2C/NVIC, 使能 EV/ER 中断. 参考 SDK I2C_Slave_Int.
 */
void MSP_SI2C_Init(eMSP_SI2C_ENUM bus);

/**
 * @brief  反初始化 I2C 从机
 * @param  bus  从机枚举号
 * @note   关闭中断, GPIO 置模拟模式.
 */
void MSP_SI2C_DeInit(eMSP_SI2C_ENUM bus);

/**
 * @brief  I2C 从机定时处理.
 * @note   用于通信超时复位, 建议 1ms~10ms 周期调用.
 */
void MSP_SI2C_Process(void);

/**
 * @brief  I2C 从机 EV 中断处理
 * @param  idx  从机枚举号 (0=eMSP_SI2C_TEST)
 * @note   从 MSP_IT.c 的 I2Cx_IRQHandler 中调用, 运行在中断上下文.
 *         处理地址匹配/数据收发/STOP 等事件.
 */
void MSP_SI2C_EV_IRQHandler(uint8_t idx);

/**
 * @brief  I2C 从机 ER 中断处理
 * @param  idx  从机枚举号
 * @note   处理 NACK 等错误事件.
 */
void MSP_SI2C_ER_IRQHandler(uint8_t idx);

/**
 * @brief  获取主机写入长度.
 */
uint16_t MSP_SI2C_RX_GetLen(eMSP_SI2C_ENUM bus);

/**
 * @brief  获取主机写入数据指针.
 */
uint8_t* MSP_SI2C_RX_GetData(eMSP_SI2C_ENUM bus);

/**
 * @brief  填充从机待发送数据.
 * @param  bus  从机枚举号
 * @param  buf  待发送数据
 * @param  len  待发送长度
 */
void MSP_SI2C_TX_SetData(eMSP_SI2C_ENUM bus, const uint8_t* buf, uint16_t len);

/**
 * @brief  获取最近一次主机写入的寄存器地址.
 * @return rx buffer 第 0 字节, 无数据时返回 0
 */
uint8_t MSP_SI2C_TX_GetRegAddr(eMSP_SI2C_ENUM bus);

/**
 * @brief  兼容旧式弱符号收包 Hook.
 */
void MSP_SI2C_RX_GetPackHook(uint8_t UserSI2C);

/**
 * @brief  兼容旧式弱符号读前填充 Hook.
 */
void MSP_SI2C_TX_FirstSendHook(uint8_t UserSI2C);

#endif
#endif
