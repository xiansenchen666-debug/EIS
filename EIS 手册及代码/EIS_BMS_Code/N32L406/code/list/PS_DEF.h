/************************************** (C) Copyright 2022-2025 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            PS_DEF.h
 * @brief           ProtocolStack 配置定义
 * @details         线协议相关的启停宏、物理链路绑定与协议地址定义统一迁移至此.
 * @attention       SSP 层不再承载线协议主配置, 后续协议统一从 ProtocolStack 层接入.
 * @author          zhuyongjun@depower.com.cn
 * @version         V1.00
 * @date            2026-05-13
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
#ifndef __PS_DEF_H__
#define __PS_DEF_H__

#include "MSP_INIT_LIST.h"

// <<< Use Configuration Wizard in Context Menu >>>

// <h>************************ ProtocolStack Router ************************
// <c1>Using UART Judge Router
// <i>启用 UART 多协议路由仲裁机
#define PS_USED_ROUTE_UART_JUDGE
// </c>
// </h>

// <h>************************ ProtocolStack CID ************************
// <c1>Using CID Protocol
// <i>启用 Depower 内部 IIC 从机协议栈(COMM IIC DEPOWER)
//#define PS_USED_PROTOCOL_CID
// </c>

// <c1>Auto init CID Protocol
// <i>自动初始化 CID 从机链路; 若同一 I2C 外设还被 MI2C 使用, 应保持关闭并由项目自行调度.
//#define PS_CID_AUTO_INIT
// </c>

//  <s>Using MSP SI2C Enum
//  <i>CID 协议绑定的 I2C 从机通道
#define PS_CID_USED_SI2C eMSP_SI2C_COMM

// <o>Slave write address<0x0-0xFE>
//  <i>N32 SDK OwnAddr1 格式, 通常填写 8bit 写地址; 读地址用于 CRC 时自动 +1.
#define PS_CID_SLAVE_ADDR (0x10)
// </h>

// <h>************************ ProtocolStack CUD ************************
// <c1>Using CUD Protocol
// <i>启用 Depower 内部 UART 协议栈
#define PS_USED_PROTOCOL_CUD
// </c>

//  <s>Using MSP UART Enum
//  <i>CUD 协议绑定的物理 UART
#define PS_CUD_USED_UART eMSP_UART_COMM

// <o>Protocol addr<0x0-0xFF>
//  <i>CUD 协议包头地址
#define PS_CUD_PROTOCOL_ADDR (0x90)
// </h>

// <h>************************ ProtocolStack Roborock ************************
// <c1>Using Roborock Host-Battery Protocol
// <i>启用石头主机-电池协议栈(BB66 + 风机透传)
//#define PS_USED_PROTOCOL_RBK
// </c>

//  <s>Using MSP UART Enum
//  <i>Roborock 协议绑定主机UART
#define PS_RBK_USED_UART eMSP_UART_COMM

//  <s>Using MSP UART Enum
//  <i>Roborock 风机透传绑定电机UART
#define PS_RBK_MOTOR_UART eMSP_UART_AUX

// <o>Protocol Header<0x0-0xFF>
//  <i>Roborock 主协议首字节
#define PS_RBK_PROTOCOL_HEADER (0xBB)

// <o>Fan Header<0x0-0xFF>
//  <i>风机透传协议首字节
#define PS_RBK_FAN_HEADER (0xAA)
// </h>

// <<< end of configuration section >>>

#endif
