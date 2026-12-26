/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            MSP_INIT_LIST.c
 * @brief           None.
 * @details         no details
 * @attention       no attention
 * @author          zhuyongjun@depower.com.cn
 * @version         V2.00
 * @date            2024-11-23
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#include "MSP_INIT_LIST.h"
#include "SSP_PROTECT.h"

#ifdef MSP_USED_MODULE_GPIO
/*******************************************************************************************************************
 * @brief      cgMSPGPIOList
 * @attention  普通GPIO用户定义表. Port: 'A'~'F', Pin: 0~15, DeInit统一为Analog模式, AF默认为GPIO_NO_AF.
 *             模式选择:        GPIO_Mode_Out_PP, GPIO_Mode_Out_OD, GPIO_Mode_Input, GPIO_Mode_Analog
 *             上下拉选择:      GPIO_Pull_Up, GPIO_Pull_Down, GPIO_No_Pull
 * @author     zhuyongjun
 *******************************************************************************************************************/
const tMSP_GPIO_LIST cgMSPGPIOList[eMSP_GPIO_MAX] =
{
    /* Port, Pin, Mode,           Pull,          DefLevel */
    { 'A',  0,  GPIO_Mode_Out_PP, GPIO_No_Pull,  1 }, /* eMSP_GPIO_AFE_TSON, 0=AFE active */
    { 'A',  2,  GPIO_Mode_Out_PP, GPIO_No_Pull,  0 }, /* eMSP_GPIO_NTC_EN1 */
    { 'A',  9,  GPIO_Mode_Out_PP, GPIO_No_Pull,  0 }, /* eMSP_GPIO_CAP_SW */
    { 'A', 10,  GPIO_Mode_Out_PP, GPIO_No_Pull,  0 }, /* eMSP_GPIO_EN_RECHG */
    { 'A', 11,  GPIO_Mode_Out_PP, GPIO_No_Pull,  0 }, /* eMSP_GPIO_MCU_DSG */
    { 'A', 12,  GPIO_Mode_Out_PP, GPIO_No_Pull,  0 }, /* eMSP_GPIO_MCU_CHG */
    { 'B',  8,  GPIO_Mode_Input,  GPIO_No_Pull,  0 }, /* eMSP_GPIO_HW_OT2_DET */
    { 'B',  9,  GPIO_Mode_Input,  GPIO_Pull_Up,  0 }, /* eMSP_GPIO_ACT */
    { 'A',  8,  GPIO_Mode_Input,  GPIO_No_Pull,  0 }, /* eMSP_GPIO_KEY_DET */
    { 'A',  3,  GPIO_Mode_Out_PP, GPIO_Pull_Up,  1 }, /* eMSP_GPIO_SPI_FLASH_WP, WP# inactive high */
};
#endif

#ifdef MSP_USED_MODULE_INT
/*******************************************************************************************************************
 * @brief      cgMSPINTList
 * @attention  N32L406 EXTI 引脚映射: 每个GPIO引脚可通过AFIO_EXTI_CFG独立映射到EXTI线.
 *             PortSource 由 GPIO_ConfigEXTILine() 内部从 GPIOA_PORT_SOURCE/GPIOB_PORT_SOURCE/... 选择.
 *             PinSource  = 引脚号 (0~15).
 *
 *             字段用法:
 *               TRIG_EVENT = Event_None → 仅调用 INTHook, 不投递事件到 FSM 队列
 *               COMM_FILTER_ENABLE = 1 → 30us 消抖后再判定电平, 合格才触发
 *               CONNECT_LEVEL = Bit_RESET → 低电平有效 (按键按下接地)
 * @author     zhuyongjun
 *******************************************************************************************************************/
const tMSP_INT_LIST cgMSPINTList[eMSP_INT_MAX] =
{
    /* eMSP_INT_SHORT_OC: PB2 low-active short-circuit input. */
    {'B', 2, GPIO_MODE_INPUT, GPIO_NO_PULL,
     .CONNECT_LEVEL = Bit_RESET, .EDGE = EXTI_Trigger_Falling, .PRIO = 2,
     .TRIG_EVENT = Event_None, .INTHook = SSP_PROTECT_ShortOcIsr, .COMM_FILTER_ENABLE = DISABLE},

    /* eMSP_INT_ACT */
    {'B', 9, GPIO_MODE_INPUT, GPIO_PULL_UP,
     .CONNECT_LEVEL = Bit_RESET, .EDGE = EXTI_Trigger_Falling, .PRIO = 3,
     .TRIG_EVENT = Event_None, .INTHook = NULL, .COMM_FILTER_ENABLE = ENABLE},

    /* eMSP_INT_KEY_DET */
    {'A', 8, GPIO_MODE_INPUT, GPIO_NO_PULL,
     .CONNECT_LEVEL = Bit_SET, .EDGE = EXTI_Trigger_Rising_Falling, .PRIO = 3,
     .TRIG_EVENT = Event_None, .INTHook = NULL, .COMM_FILTER_ENABLE = ENABLE},
};
#endif

#ifdef MSP_USED_MODULE_PWM
/*******************************************************************************************************************
 * @brief      cgMSPPWMList
 * @attention  PWM用户定义表, 直接填写结构体字段:
 *               Port('A'~'D'), Pin(0~15), AF(SDK宏), TIMx(SDK宏), ChannelNum(1~4),
 *               InitFreqHz(Hz), InitDuty(0~DUTY_MAX)
 *             N32L406 可用定时器: TIM1/TIM8(高级), TIM2/TIM3/TIM4/TIM5(通用), TIM9(通用)
 *             TIM4已被MSP_TIM占用(1ms中断+MONITOR计数)
 *             N32L406 AF映射参考:
 *               TIM1_CH1=PA8(AF2), TIM1_CH2=PA9(AF2), TIM1_CH3=PA10(AF2), TIM1_CH4=PA11(AF2)
 *               TIM2_CH1=PA0(AF2)/PA15(AF2), TIM2_CH2=PA1(AF2), TIM2_CH3=PA2(AF2), TIM2_CH4=PA3(AF2)
 *               TIM9_CH1=PA2(AF1)/PB12(AF1)
 * @author     zhuyongjun
 *******************************************************************************************************************/
const tMSP_PWM_LIST cgMSPPWMList[eMSP_PWM_Max] =
{
    /* Port, Pin, AF,        TIMx,  CH, Freq, Duty */
};
#endif

#ifdef MSP_USED_MODULE_ADC
/*******************************************************************************************************************
 * @brief      cgMSPADCList
 * @attention  ADC用户定义表,定义管脚,ADC Channel.
 *             N32L406 ADC通道映射:
 *               CH1=PA0, CH2=PA1, CH3=PA2, CH4=PA3, CH5=PA4, CH6=PA5,
 *               CH7=PA6, CH8=PA7, CH9=PB0, CH10=PB1
 * @author     zhuyongjun
 *******************************************************************************************************************/
const tMSP_ADC_LIST cgMSPADCList[eMSP_ADC_Max] =
{
    /* port, pin, channel */
    { 'A', 1, ADC_CH_2_PA1 }, /* eMSP_ADC_NTC1_DR19 */
    { 'B', 0, ADC_CH_9_PB0 }, /* eMSP_ADC_NTC2_DR19 */
    { 'B', 1, ADC_CH_10_PB1 }, /* eMSP_ADC_CURRENT_PB1_DR19: I_S */
};
#endif

#ifdef MSP_USED_MODULE_UART
/*******************************************************************************************************************
 * @brief      cgMSPUARTList
 * @attention  UART用户定义表. RX固定DMA+IDLE, TX固定TXE+ringbuf.
 *             上下拉选择:      GPIO_PULL_UP, GPIO_PULL_DOWN, GPIO_NO_PULL
 *             AF选择:          GPIO_AF1_USART1 / GPIO_AF4_USART1 (使用SDK标准宏)
 *             RE_Port=0表示不使用RS485方向控制
 * @author     zhuyongjun
 *******************************************************************************************************************/
const tMSP_UART_LIST cgMSPUARTList[eMSP_UART_MAX] =
{
    /* USARTx, Baud, TX, RX, RE, RE_Level, RX_DMA_Ch, IRQ_Prio */
    /* Match EIS_n32l406_4 upper-PC wake port: USART2, PB4 TX, PB5 RX. */
    { USART2, 115200, 'B',  4, GPIO_PULL_UP, GPIO_AF4, 'B',  5, GPIO_PULL_UP, GPIO_AF6,
      0, 0, GPIO_NO_PULL, 0, DMA_CH4, 3 }, /* eMSP_UART_COMM */
    { USART1, 19200, 'B',  6, GPIO_NO_PULL, GPIO_AF6, 'B',  7, GPIO_NO_PULL, GPIO_AF6,
      0, 0, GPIO_NO_PULL, 0, DMA_CH2, 3 }, /* eMSP_UART_4G */
    { USART3, 38400, 'B', 10, GPIO_NO_PULL, GPIO_AF0, 'B', 11, GPIO_NO_PULL, GPIO_AF5,
      0, 0, GPIO_NO_PULL, 0, DMA_CH6, 3 }, /* eMSP_UART_ONEWIRE */
};
#endif

#ifdef MSP_USED_MODULE_MI2C
/*******************************************************************************************************************
 * @brief           cgMSPMI2CList
 * @attention       I2C 主机定义表 (轮询模式). 只需配 I2C号, 波特率, SCL/SDA 管脚.
 *                  寄存器地址宽度通过调用 MSP_MI2C_Write/Read (8bit) 或 Write16/Read16 (16bit) 区分.
 * @author          zhuyongjun
 *******************************************************************************************************************/
const tMSP_MI2C_LIST cgMSPMI2CList[eMSP_MI2C_Max] =
{
    /* I2Cx, BaudRate, SCL, SDA */
};
#endif

#ifdef MSP_USED_MODULE_SI2C
/*******************************************************************************************************************
 * @brief           cgMSPSI2CList
 * @attention       I2C 从机定义表 (中断模式). 只需配 I2C号, 波特率, 本机地址, SCL/SDA 管脚, 中断优先级.
 *                  EV/ER_IRQn 由模块内部根据 I2Cx 自动选择, PB6/PB7 参考 SDK I2C_Slave_Int.
 * @author          zhuyongjun
 *******************************************************************************************************************/
const tMSP_SI2C_LIST cgMSPSI2CList[eMSP_SI2C_Max] =
{
    // I2Cx,  BaudRate, OwnAddr, SclPort, SclPin,     SclAf,    SdaPort, SdaPin,     SdaAf,    EV_Prio, ER_Prio
    // eMSP_SI2C_COMM
};
#endif

#ifdef MSP_USED_MODULE_SPI
/*******************************************************************************************************************
 * @brief      cgMSPSPIList
 * @attention  I2C主机用户定义表,定义SPI号,分频系数(2~256),CS,CLK,MISO,MOSI管脚,AF号.
 *             此处配置有个值得注意的地方,如用杜邦线测试,时钟频率不能过高,有可能导致数据错乱.
 * @author     zhuyongjun
 *******************************************************************************************************************/
const tMSP_SPI_LIST cgMSPSPIList[eMSP_SPI_Max] =
{
    /* SPIx, Prescaler, CS, CLK, MISO, MOSI */
    { SPI2, SPI_BR_PRESCALER_16, 'B', 12, 'B', 13, GPIO_AF0, 'B', 14, GPIO_AF0, 'B', 15, GPIO_AF0 },
    { SPI1, SPI_BR_PRESCALER_32, 'A',  4, 'A',  5, GPIO_AF0, 'A',  6, GPIO_AF0, 'A',  7, GPIO_AF0 },
};

#endif
