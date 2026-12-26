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
 
#ifndef __MSP_TYPE_H__
#define __MSP_TYPE_H__

#include "n32l40x.h"
#include "n32l40x_conf.h"
#include "MSP_DEF.h"

/********************************************************************************************************************************/
#ifdef MSP_USED_MODULE_GPIO
typedef struct
{
    char     Port;         // 'A','B','C','F' — 通过ASCII码换算GPIOx和RCC时钟
    uint8_t  Pin;          // 0~15 — 通过位移换算SDK的GPIO_PIN_X
    uint32_t Mode;         // GPIO_MODE_xxx
    uint32_t Pull;         // GPIO_PULL_xxx / GPIO_NO_PULL
    uint8_t  DefLevel;     // 默认输出电平
}tMSP_GPIO_LIST;

extern void MSP_GPIO_Init_Pin(GPIO_Module* GPIOx, uint32_t Pin, uint32_t Mode, uint32_t Pull, uint32_t Alternate);
extern void MSP_GPIO_InitPort(char port, uint8_t pin, uint32_t mode, uint32_t pull);
extern GPIO_Module* MSP_GPIO_GetPortBase(char port);
extern uint16_t MSP_GPIO_PinMaskFromNum(uint8_t pin);
#endif
/********************************************************************************************************************************/
#ifdef MSP_USED_MODULE_INT
typedef struct
{
    char                Port;           // 'A','B','C','F'
    uint8_t             Pin;            // 0~15
    uint32_t            Mode;           // GPIO_MODE_xxx
    uint32_t            Pull;           // GPIO_PULL_xxx / GPIO_NO_PULL
    Bit_OperateType     CONNECT_LEVEL;  // 有效连接电平 (Bit_SET/Bit_RESET)
    EXTI_TriggerType    EDGE;           // Falling / Rising / Rising_Falling
    uint8_t             PRIO;           // NVIC 优先级
    uint8_t             TRIG_EVENT;     // 触发状态机事件 (Event_None 表示仅回调)
    void (*INTHook)(void);              // 中断回调函数 (可为 NULL)
    uint8_t             COMM_FILTER_ENABLE; // 通信滤波使能 (30us消抖)
}tMSP_INT_LIST;
#endif
/********************************************************************************************************************************/
#ifdef MSP_USED_MODULE_PWM
// N32L406 可用定时器: TIM1(TIM8) 高级定时器(APB2), TIM2/3/4/5 通用定时器(APB1), TIM9 通用定时器(APB1)
// TIM4已被MSP_TIM占用(1ms中断+MONITOR计数), 其余定时器可自由分配给PWM
// AF映射参考(来自N32L40x用户手册):
//   TIM1_CH1=PA8(AF2),  TIM1_CH2=PA9(AF2),  TIM1_CH3=PA10(AF2),  TIM1_CH4=PA11(AF2)
//   TIM2_CH1=PA0(AF2)/PA15(AF2), TIM2_CH2=PA1(AF2), TIM2_CH3=PA2(AF2), TIM2_CH4=PA3(AF2)
// 其余(RCC/高级定时器判断/OC函数)由MSP_PWM.c内部从TIMx指针自动推导, 用户无需关心

typedef struct
{
    char        Port;          // 'A'~'F'
    uint8_t     Pin;           // 0~15
    uint8_t     AF;            // SDK宏, 如 GPIO_AF3, GPIO_AF11
    TIM_Module* TIMx;          // SDK宏, 如 TIM1, TIM3
    uint8_t     ChannelNum;    // 通道号: 1~4
    uint32_t    InitFreqHz;    // 初始频率(Hz)
    int16_t     InitDuty;      // 初始占空比 (0~MSP_PWM_DUTY_MAX)
} tMSP_PWM_LIST;
#endif
/********************************************************************************************************************************/
#ifdef MSP_USED_MODULE_ADC
#pragma pack(1)

typedef struct
{
    char port;
    uint8_t pin;
    uint8_t ADC_Channel;
}tMSP_ADC_LIST;

#pragma pack()
#endif
/********************************************************************************************************************************/
#ifdef MSP_USED_MODULE_UART
/**
  * @struct   tMSP_UART_LIST
  * @brief   UART初始化定义表. RX固定DMA+IDLE, TX固定TXE+ringbuf.
  * @details 若RE_Port=0则不使用RS485方向控制.
  */
typedef struct
{
    USART_Module* USARTx;      // USART1/2/3 or UART4/5
    uint32_t BaudRate;
    // TX pin
    char     TX_Port;           // 'A'~'F', 0=unused
    uint8_t  TX_Pin;            // 0~15
    uint32_t TX_Pull;
    uint8_t  TX_AF;
    // RX pin
    char     RX_Port;
    uint8_t  RX_Pin;
    uint32_t RX_Pull;
    uint8_t  RX_AF;
    // RE pin (RS485)
    char     RE_Port;
    uint8_t  RE_Pin;
    uint32_t RE_Pull;
    uint8_t  RE_ConnectLevel;
    // RX DMA channel
    DMA_ChannelType* RX_DMA_Ch;
    // IRQ priority
    uint8_t  IRQ_Priority;
} tMSP_UART_LIST;
#endif
/********************************************************************************************************************************/
#ifdef MSP_USED_MODULE_MI2C
typedef struct {
    I2C_Module*     I2Cx;
    uint32_t        BaudRate;
    char            SclPort;    uint8_t SclPin;    uint8_t SclAf;
    char            SdaPort;    uint8_t SdaPin;    uint8_t SdaAf;
} tMSP_MI2C_LIST;
#endif

/********************************************************************************************************************************/
#ifdef MSP_USED_MODULE_SI2C
typedef struct {
    I2C_Module*     I2Cx;
    uint32_t        BaudRate;
    uint8_t         OwnAddr;
    char            SclPort;    uint8_t SclPin;    uint8_t SclAf;
    char            SdaPort;    uint8_t SdaPin;    uint8_t SdaAf;
    uint8_t         EV_Priority;
    uint8_t         ER_Priority;
} tMSP_SI2C_LIST;
#endif

#pragma pack()
#endif
/********************************************************************************************************************************/

#ifdef MSP_USED_MODULE_SPI
#pragma pack(1)
/**
  * @struct   tMSP_MI2C_LIST
  * @brief    I2C管脚定义
  * @details  None
  */
typedef struct
{
    SPI_Module*     SPIx;               		/* SPI模型  */
    
    uint16_t        Prescaler;                  /* 分配系数 */

    char            CSPort;					    /* 片选GPIO ('A'~'F') */
    uint8_t         CSPin;						/* 片选引脚 (0~15) */

    char            CLKPort;					/* 时钟GPIO */
    uint8_t         CLKPin;						/* 时钟引脚 */
    uint8_t         CLKAf;						/* 时钟复用 */

    char            MISOPort;					/* 输入数据GPIO */
    uint8_t         MISOPin;					/* 输入数据引脚 */
    uint8_t         MISOAf;						/* 输入数据复用 */

    char            MOSIPort;					/* 输出数据GPIO */
    uint8_t         MOSIPin;					/* 输出数据引脚 */
    uint8_t         MOSIAf;						/* 输出数据复用 */
} tMSP_SPI_LIST;

#pragma pack()
#endif
/********************************************************************************************************************************/
