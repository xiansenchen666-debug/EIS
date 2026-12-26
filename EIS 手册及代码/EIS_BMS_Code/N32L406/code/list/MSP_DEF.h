/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            MSP_DEF.h
 * @brief           None.
 * @details         no details
 * @attention       no attention
 * @author          zhuyongjun@depower.com.cn
 * @version         V2.00
 * @date            2024-11-23
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
 
#ifndef __MSP_DEF_H__
#define __MSP_DEF_H__

// <<< Use Configuration Wizard in Context Menu >>>

// RT-Thread 兼容类型定义 (裸机环境无需完整RT-Thread)
#ifndef __RT_DEF_H__
typedef long rt_err_t;
#define RT_EOK    0
#define RT_ERROR  1
#endif

// <h>************************ GPIO Configuration ************************
// <c1>Using GPIO Module
// <i>是否使用GPIO模块
#define MSP_USED_MODULE_GPIO
// </c>
// </h>


// <h>************************ INT Configuration ************************
// <c1>Using Interrupt Module
// <i>是否使用中断INT模块
#define MSP_USED_MODULE_INT
// </c>
// </h>

// <h>************************ UART Configuration ************************
// <c1>Using UART Module
// <i>是否使用UART模块
#define MSP_USED_MODULE_UART
// </c>


// <o>the max length of uart buffer<64-256>
//  <i>Default: 200
#define MSP_UART_BUFSIZE (256)                      // 通信收发buff最大长度
// <o>the uart tx timeout(ms)<100-10000>
//  <i>Default: 5000
#define MSP_UART_SEND_TIMEOUTMS (5000)              // 发送超时

// <o>the uart rx idle time to trigger dma ringbuf reset(ms)<1000-10000>
//  <i>Default: 2000
#define MSP_UART_RX_IDLE_RST_TIMEOUTMS (2000)       // 静默超时触发重置的判决时间

// <c1>Using UART TEST Module
// <i>是否使用UART测试模块(仅调试,量产关闭)
//#define MSP_UART_TEST_ENABLE
// </c>

// </h>

// <h>************************ SLEEP Configuration ************************
// <c1>Using SLEEP Module
// <i>是否使用SLEEP低功耗休眠模块(TIM6+LSI唤醒)
//#define MSP_USED_MODULE_SLEEP
// </c>

// </h>

// <h>************************ SPI Configuration ************************

// <c1>Using SPI Module
// <i>是否使用SPI模块
#define MSP_USED_MODULE_SPI
// </c>

// <o>the spi dummy byte<0x00-0xFF>
//  <i>Default: 0xFF
#define MSP_SPI_DUMMY_BYTE (0xFF)                      // SPI接收数据时发送的虚拟数据

// <o>the spi send data timeout ms<0-1000>
//  <i>Default: 200
#define MSP_SPI_SEND_TIMEOUT (200)                    // SPI发送超时时间设置

// <o>Set SPI used txdma channel
//  <i>Default: CH1
//  <0=> CH1
//  <1=> CH2
//  <2=> CH3
//  <3=> CH4
//  <4=> CH5
#define MSP_SPI_TXDMA_SELECT 0

#if (MSP_SPI_TXDMA_SELECT == 0)
	#define MSP_SPI_USED_TXDMACH		DMA_CH1
#elif (MSP_SPI_TXDMA_SELECT == 1)
	#define MSP_SPI_USED_TXDMACH		DMA_CH2
#elif (MSP_SPI_TXDMA_SELECT == 2)
	#define MSP_SPI_USED_TXDMACH		DMA_CH3
#elif (MSP_SPI_TXDMA_SELECT == 3)
	#define MSP_SPI_USED_TXDMACH		DMA_CH4
#elif (MSP_SPI_TXDMA_SELECT == 4)
	#define MSP_SPI_USED_TXDMACH		DMA_CH5
#endif

// <o>Set SPI used rxdma channel
//  <i>Default: CH1
//  <0=> CH1
//  <1=> CH2
//  <2=> CH3
//  <3=> CH4
//  <4=> CH5
#define MSP_SPI_RXDMA_SELECT 1

#if (MSP_SPI_RXDMA_SELECT == 0)
	#define MSP_SPI_USED_RXDMACH		DMA_CH1
#elif (MSP_SPI_RXDMA_SELECT == 1)
	#define MSP_SPI_USED_RXDMACH		DMA_CH2
#elif (MSP_SPI_RXDMA_SELECT == 2)
	#define MSP_SPI_USED_RXDMACH		DMA_CH3
#elif (MSP_SPI_RXDMA_SELECT == 3)
	#define MSP_SPI_USED_RXDMACH		DMA_CH4
#elif (MSP_SPI_RXDMA_SELECT == 4)
	#define MSP_SPI_USED_RXDMACH		DMA_CH5
#endif
// </h>


// <h>************************ MI2C Configuration ************************
// <c1>Using MI2C Module
// <i>是否使用MI2C模块
//#define MSP_USED_MODULE_MI2C
// </c>

// <o>the max length of mi2c buffer<64-256>
//  <i>Default: 200
#define MSP_MI2C_BUF_SIZE	256	                  /* I2C传输buf大小 */
// <o>Prevents interrupts from locking timeout<32768-1000000>
//  <i>Default: 65536
#define MSP_MI2C_WATCHDOGCOUNT 120000              /* I2C通信看门狗超时时间 */

// <o>MI2C START phase timeout(ms) <1-10>
//  <i>产生START信号及等待EV5的timeout, 无设备时快速退出. Default: 2
#define MSP_MI2C_TO_START     2
// <o>MI2C ADDR phase timeout(ms) <1-20>
//  <i>发送设备地址后等待EV6应答的timeout. Default: 5
#define MSP_MI2C_TO_ADDR      5
// <o>MI2C DATA phase timeout(ms) <10-500>
//  <i>数据收发/STOP/BUSY清除的超时, 从机可延展时钟. Default: 200
#define MSP_MI2C_TO_DATA      200
// </h>

// <h>************************ SI2C Configuration ************************
// <c1>Using SI2C Module
// <i>是否使用SI2C模块
//#define MSP_USED_MODULE_SI2C
// </c>
// <c1>Using SI2C1
// <i>Using SI2C1
//#define MSP_USED_SI2C1
// </c>
// <c1>Using SI2C2
// <i>Using SI2C2
//#define MSP_USED_SI2C2
// </c>

// <o>the max length of si2c buffer<64-256>
//  <i>Default: 256
#define MSP_SI2C_BUF_SIZE 256

// <o>SI2C transaction timeout(ms)<100-5000>
//  <i>通信开始后长时间未收到 STOP/NACK 时自动复位
#define MSP_SI2C_COMM_TIMEOUT_MS 1000

// <c1>Using SI2C Oneboot
// <i>Using SI2C Oneboot
//#define MSP_USED_SI2C_ONEBOOT
// </c>

// </h>

// <h>************************ PWM Configuration ************************
// <c1>Using PWM Module
// <i>是否使用PWM模块
//#define MSP_USED_MODULE_PWM
// </c>
// <o>the max pwm frequency limitation<100-20000>
//  <i>Default: 3000
#define MSP_PWM_FREQ_HIGH 20000              // 定义PWM最高频率
// <o>the min pwm frequency limitation<1-1000>
//  <i>Default: 1000
#define MSP_PWM_FREQ_LOW  1                 // 定义PWM最低频率
// <o>the max pwm duty limitation<16-1024>
//  <i>Default: 100
#define MSP_PWM_DUTY_MAX 1024             // 定义PWM最大占空比  
// </h>

// <h>************************ ADC Configuration ************************
// <c1>Using ADC Module
// <i>是否使用ADC模块(轮询方式, 不使用DMA)
#define MSP_USED_MODULE_ADC
// </c>

// </h>

// <h>************************ COMP Configuration ************************
// <c1>Using COMP Module
// <i>是否使用比较器模块
//#define MSP_USED_MODULE_COMP
// </c>
// </h>

// <h>************************ CRC Configuration ************************
// <c1>Using CRC_CCITT look-up table
// <i>Using CRC_CCITT look-up table
#define MSP_CRC16_FAST// 该宏开关定义是否通过查表方式实现CRC16-CCITT
// </c>
// </h>

// <h>************************ FLASH Configuration ************************
// <o>MCU FLASH Page Size<128-4095>
// <i>MCU FLASH页大小
#define MSP_FLASH_PAGE_SIZE 2048
// <o>MCU FLASH Total Size<1024-1048576>
// <i>MCU FLASH总大小
#define MSP_FLASH_TOTAL_SIZE 0x20000
// </h>

// <h>************************ MONITOR Configuration ************************
// <c1>Using MONITOR Module
// <i>是否使用系统监控模块(主循环阻塞检测)
#define MSP_USED_MODULE_MONITOR
// </c>

// <o>Block threshold (us)<1000-1000000>
//  <i>两次采样间隔超过此值判定为阻塞事件
//  <i>采样周期约10ms, 阈值应高于正常周期, 如15000us=15ms
//  <i>Default: 15000 (15ms)
#define MSP_MONITOR_BLOCK_THRESHOLD_US   (15000)

// <o>Report sample count<100-10000>
//  <i>每采集多少次后输出一次统计报告
//  <i>采样间隔约10ms, 500次≈5秒
//  <i>Default: 500
#define MSP_MONITOR_REPORT_COUNT         (500)

// </h>

// <<< end of configuration section >>>
#endif
