/*
 *  @file bq797xx.h
 *
 *  @author Vince Toledo - Texas Instruments Inc.
 *  @date February 2020
 *  @version 1.2
 *  @note Built with CCS for Hercules Version: 8.1.0.00011
 *  @note Built for TMS570LS1224 (LAUNCH XL2)
 */

/*****************************************************************************
**
**  Copyright (c) 2011-2019 Texas Instruments
**
******************************************************************************/


#ifndef BQ797xx_H_
#define BQ797xx_H_


#include "string.h"
#include "MSP_INIT_LIST.h"
#include "bsp_bq7982x_regs.h"
#include "bsp_bq7982x_regs_types.h"
#include "bsp_bq7982x_data_types.h"

/*
 * BQ7982X 专用通信层公开接口。
 * 上层只应通过 WriteReg/ReadReg 访问 BQ 寄存器；WriteFrame、Receive_TO
 * 等函数负责协议细节。MSP_SPI/MSP_GPIO 只是该层调用的硬件适配接口。
 */

/* ============================================================================ */
/* WAKE Ping 引脚定义 */
/* ============================================================================ */

#define MSP_WAKE_NPCS_PORT      GPIOB
#define MSP_WAKE_NPCS_PIN       GPIO_PIN_12

#define MSP_WAKE_PSCLK_PORT     GPIOB
#define MSP_WAKE_PSCLK_PIN      GPIO_PIN_13

#define MSP_WAKE_PSDI_PORT      GPIOB
#define MSP_WAKE_PSDI_PIN       GPIO_PIN_15

#define MSP_BQ7982X_SPI         eMSP_SPI_AFE
#define mySPI0_BASE             (cgMSPSPIList[MSP_BQ7982X_SPI].SPIx)

#define MAXBYTES (26*3)     // 单次连续读取的最大数据字节数，用于上层接收缓冲区尺寸。


#define TOTALBOARDS 1       // 当前产品只允许一个 BQ7982X，禁止未验证的多板堆叠。

/* 多板帧控制和响应映射尚未在本硬件验证；配置不为 1 时直接编译失败，
 * 防止生成表面可用但地址映射不安全的固件。 */
#if (TOTALBOARDS != 1)
#error "This firmware currently supports exactly one BQ7982X device"
#endif

#define ACTIVECHANNELS 13
#define GADC_ACTIVECHANNEL 20
#define ACTIVECHANNELS_C 1

#define BRIDGEDEVICE 1

/* DR19 原理图引脚分配：EIS_PWM 复用 GPIO8，AFE NTC 接 GPIO19。
 * 用编译期约束防止以后改板级配置时把两项错误地放到同一引脚。 */
#define BQ7982X_EIS_PWM_GPIO_NUMBER  8u
#define BQ7982X_NTC_GPIO_NUMBER      19u
#if (BQ7982X_EIS_PWM_GPIO_NUMBER == BQ7982X_NTC_GPIO_NUMBER)
#error "BQ7982X NTC GPIO must not share the EIS_PWM pin"
#endif

void DEVICE_DELAY_US(uint32_t us);

#define FRMWRT_SGL_R	0x10    // 单设备读。
#define FRMWRT_SGL_W	0x18    // 单设备写。
#define FRMWRT_ALL_R	0x00    // 广播读。
#define FRMWRT_ALL_W	0x08    // 广播写。
#define FRMWRT_STK_R    0xFF    // 未支持的堆栈读哨兵值。
#define FRMWRT_STK_W    0xFF    // 未支持的堆栈写哨兵值。

/**
 * Parameter
 * Resolution for VC/CB/GPIO/D1/D2/REF4V/TSREF
 */
#define VLSB_STANDARD 100       // uV/LSB
#define VLSB_STANDARD_F 0.0001  // V/LSB
#define VLSB_CS 0.0001f         // mV/LSB

/* DR19 EIS 电流路径上的 2 mΩ 分流电阻。固件统一使用该值把 CS 电压
 * 换算为 A，并把 V/I 换算为 Ω，避免不同上位机重复配置后产生单位偏差。 */
#define BQ7982X_CURRENT_SHUNT_OHM 0.002f
#define VLSB_GPIO_RATIO 0.005   //%/LSB
#define CLSB_CS_AC 2.4       // uV/LSB
#define VLSB_Vcell_AC 2.4       // uV/LSB


// 唤醒接口：只产生 BQ 所需物理脉冲，不执行地址分配或寄存器配置。
void Wake798XX_PingInit(void);
void Wake798XX();
void SleepWake798XX(void);
uint16_t CRC16(uint8_t *pBuf, int nLen); // 计算 BQ 帧 CRC16。

// 协议帧接口：通常由 WriteReg/ReadReg 间接调用，上层业务不应自行拼帧。
int WriteFrame(uint8_t bID, uint16_t wAddr, uint8_t * pData, uint8_t bLen, uint8_t bWriteType);
int ReadFrameReq(uint8_t bID, uint16_t wAddr, uint8_t bByteToReturn, uint8_t bWriteType);
int WriteReg(uint8_t bID, uint16_t wAddr, uint64_t dwData, uint8_t bLen, uint8_t bWriteType); // BQ 寄存器写入口。
int ReadReg(uint8_t bID, uint16_t wAddr, uint8_t * pData, uint8_t bLen, uint32_t dwTimeOut, uint8_t bWriteType); // BQ 寄存器读入口。
int BQ7982X_ValidateReadFrames(
    const uint8_t *pData, uint8_t bID, uint16_t wAddr, uint8_t bLen,
    uint8_t bReadType, int received);


#endif /* BQ79606_H_ */
//EOF
