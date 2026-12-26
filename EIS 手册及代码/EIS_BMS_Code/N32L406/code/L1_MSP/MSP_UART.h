/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            MSP_UART.h
 * @brief           UART驱动模块. RX固定DMA circular+IDLE中断+lwrb, TX固定TXE中断+lwrb ringbuf.
 *                  Process由软件定时器自动驱动(每通道1ms),无需外部调用.
 * @author          zhuyongjun@depower.com.cn
 * @version         V3.10
 * @date            2025-05-06
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
#ifndef _MSP_UART_H_
#define _MSP_UART_H_

#include "MSP_DEF.h"
#ifdef MSP_USED_MODULE_UART

extern uint8_t gsUART_IRQIndex[5]; /**< @brief Interrupt vector to UART resource index map. */

/*******************************************************************************************************************
 * @brief      MSP_UART_Init
 * @attention  串口初始化. RX:DMA circular+IDLE, TX:TXE+ringbuf. 自动启动1ms软件定时器驱动Process.
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern void MSP_UART_Init(eMSP_UART_ENUM UserUART);

/*******************************************************************************************************************
 * @brief      MSP_UART_DeInit
 * @attention  串口反初始化. 停止定时器,关闭DMA/USART/NVIC,GPIO恢复Analog.
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern void MSP_UART_DeInit(eMSP_UART_ENUM UserUART);

/*******************************************************************************************************************
 * @brief      MSP_UART_GetPack
 * @attention  零拷贝获取接收数据. IDLE超时后返回有效数据包.
 *             **零拷贝生命周期约束** — ptr1/ptr2指向rx_buf内部, DMA circular在后台持续写入.
 *             调用方必须在本次处理结束前立即调用RX_Commit, 不得在持有指针期间让出CPU(含delay/blocking调用).
 *             否则DMA覆盖或EMC重置可能使指针所指数据失效.
 *
 *             **选型建议 (GetPack vs LinearReadData)**：
 *             1. 直接操作ptr: 适用于完全不会发生粘包或无需分包的极致场景。
 *             2. 结合 MSP_UART_LinearReadData: 推荐做法。GetPack 负责处理硬件 Idle 超时和内存导出，LinearReadData 负责屏蔽底层环形缓冲区的物理回绕，提供一个类似数组的虚拟线性访问视图。极大地简化了多帧解析和校验逻辑。
 *
 * @param      ptr1/len1: 第一个连续数据段
 * @param      ptr2/len2: 回绕的第二段(NULL且len=0表示无回绕)
 * @return     true: 有数据包, false: 超时未到或无数据
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern bool MSP_UART_GetPack(eMSP_UART_ENUM UserUART, uint8_t** ptr1, uint16_t* len1, uint8_t** ptr2, uint16_t* len2, uint32_t timeout_ms);

/*******************************************************************************************************************
 * @brief      MSP_UART_LinearReadData
 * @attention  按偏移量获取接收缓冲数据,支持粘包处理.
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern uint8_t MSP_UART_LinearReadData(uint8_t* ptr1, uint16_t len1, uint8_t* ptr2, uint16_t len2, uint16_t offset);

/*******************************************************************************************************************
 * @brief      MSP_UART_RX_Commit
 * @attention  数据处理完毕后,提交已消费的长度,推进ringbuf读指针.
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern void MSP_UART_RX_Commit(eMSP_UART_ENUM UserUART, uint16_t len);

/*******************************************************************************************************************
 * @brief      MSP_UART_SendPack
 * @attention  发送数据入队ringbuf. 若TX空闲则立即启动首字节发送(绕开1ms定时器延迟).
 *             返回实际入队字节数.
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern uint16_t MSP_UART_SendPack(eMSP_UART_ENUM UserUART, uint8_t* data, uint16_t len);

/**
 * @brief      Enqueue one complete frame or enqueue nothing.
 * @return     len on success, 0 when the TX ring has insufficient space.
 */
extern uint16_t MSP_UART_SendPack_Atomic(eMSP_UART_ENUM UserUART, uint8_t* data, uint16_t len);

/*******************************************************************************************************************
 * @brief      MSP_UART_Sendpack_EnqueueData / MSP_UART_StartTx
 * @attention  分离入队与触发发送步骤. 允许多次调用EnqueueData无间隔拼接多个数据块,最后一次调用StartTx触发发送.
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern uint16_t MSP_UART_Sendpack_EnqueueData(eMSP_UART_ENUM uart, uint8_t* data, uint16_t len);
extern void MSP_UART_StartTx(eMSP_UART_ENUM uart);

/*******************************************************************************************************************
 * @brief      MSP_UART_SendPack_Block
 * @attention  发送数据入队ringbuf,阻塞至全部发送完毕或超时. 用rt_thread_mdelay(1)让出CPU.
 *             若ringbuf空间不足以容纳全部数据则立即返回false,不阻塞.
 * @param      timeout_ms: 超时时间(ms), 可用 MSP_UART_SEND_TIMEOUTMS
 * @return     true: 全部入队且发送完毕, false: 入队失败或超时
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern bool MSP_UART_SendPack_Block(eMSP_UART_ENUM UserUART, uint8_t* data, uint16_t len, uint32_t timeout_ms);

/*******************************************************************************************************************
 * @brief      MSP_UART_IRQHANDLER
 * @attention  UART中断统一入口,由MSP_IT.c调用.
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern void MSP_UART_IRQHANDLER(eMSP_UART_ENUM UserUART);

/*******************************************************************************************************************
 * @brief      MSP_UART_Process
 * @attention  UART软件定时器Process回调,需注册到软件定时器表(1ms周期).
 *             负责TX启动/TX完成RE翻转/TX超时看门狗/RX DMA静默重置.
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern void MSP_UART_Process(void);
/* True after queued bytes and the final hardware stop bit have drained. */
extern bool MSP_UART_IsTxIdle(eMSP_UART_ENUM uart);

#ifdef MSP_UART_TEST_ENABLE
extern void MSP_UART_TestProcess(void);
#endif

#endif
#endif
