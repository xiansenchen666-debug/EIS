/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            MSP_UART.c
 * @brief           UART driver module for N32L406.
 * @details         RX: DMA circular + IDLE中断 + lwrb零拷贝
 *                  TX: TXE中断 + lwrb ringbuf, Process由软件定时器驱动(1ms)
 *                  RS485 RE: 自动控制方向, TC后延时再翻转
 *                  TX glitch fix: preload the inactive level before switching directly to AF
 *                  EMC防护: NDTR合法性检查, ringbuf溢出保护, DMA/ringbuf静默重置, TX超时看门狗
 * @author          zhuyongjun@depower.com.cn
 * @version         V4.00
 * @date            2025-05-09
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#include "MSP_INIT_LIST.h"
#include "MSP_GPIO.h"
#include "lwrb.h"
#include "ProjectConfig.h"
#include "n32l40x_usart.h"
#include "n32l40x_dma.h"
#include "misc.h"

#include <stdio.h>

const uint8_t gMspUART_Ver = (4);// 模块版本号

#ifdef MSP_USED_MODULE_UART

#define MSP_UART_RE_DELAY_MS 1  // RS485 RE翻转延时(ms)

/* ==================================================================================================================
 * 内部类型与状态
 * ================================================================================================================== */

typedef struct {
    // RX
    lwrb_t rx_rb;
    uint8_t rx_buf[MSP_UART_BUFSIZE];
    volatile uint32_t rx_last_tick;
    uint16_t rx_dma_write_pos;
    volatile uint32_t rx_dma_wrap_count;
    uint32_t rx_dma_last_wrap_count;
    DMA_ChannelType* rx_dma_ch;

    // RX error counters
    uint16_t err_ore;
    uint16_t err_fe;
    uint16_t err_ne;

    // TX
    lwrb_t tx_rb;
    uint8_t tx_buf[MSP_UART_BUFSIZE];
    volatile bool tx_busy;
    volatile bool tx_done;
    volatile uint32_t tx_start_tick;

    // RE (cached in Init, Process只写电平)
    volatile uint32_t re_delay_tick;
    GPIO_Module* re_gpio;
    uint16_t re_pin_mask;
    uint8_t re_connect_level;

    // Init flag
    bool initialized;
} tUartState;

static tUartState gState[eMSP_UART_MAX];

// 记录串口对应枚举序号
uint8_t gsUART_IRQIndex[5] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

/* ==================================================================================================================
 * 内部辅助函数
 * ================================================================================================================== */

static uint32_t GetDmaRemapRx(USART_Module* USARTx)
{
    if (USARTx == USART1) return DMA_REMAP_USART1_RX;
    if (USARTx == USART2) return DMA_REMAP_USART2_RX;
    if (USARTx == USART3) return DMA_REMAP_USART3_RX;
    if (USARTx == UART4)  return DMA_REMAP_UART4_RX;
    if (USARTx == UART5)  return DMA_REMAP_UART5_RX;
    return 0;
}

/**
 * @brief   Map N32L406 USART/UART instance to compact IRQ index.
 * @param   USARTx USART/UART instance.
 * @return  Index in gsUART_IRQIndex, or 0xFF for invalid instance.
 */
static uint8_t UART_GetHwIndex(USART_Module* USARTx)
{
    if (USARTx == USART1) return 0U;
    if (USARTx == USART2) return 1U;
    if (USARTx == USART3) return 2U;
    if (USARTx == UART4) return 3U;
    if (USARTx == UART5) return 4U;
    return 0xFFU;
}

/**
 * @brief   Map N32L406 USART/UART instance to IRQn.
 * @param   USARTx USART/UART instance.
 * @return  NVIC IRQ number.
 */
static IRQn_Type UART_GetIRQn(USART_Module* USARTx)
{
    if (USARTx == USART1) return USART1_IRQn;
    if (USARTx == USART2) return USART2_IRQn;
    if (USARTx == USART3) return USART3_IRQn;
    if (USARTx == UART4) return UART4_IRQn;
    return UART5_IRQn;
}

static IRQn_Type UART_GetDmaIRQn(DMA_ChannelType* channel)
{
    if (channel == DMA_CH1) return DMA_Channel1_IRQn;
    if (channel == DMA_CH2) return DMA_Channel2_IRQn;
    if (channel == DMA_CH3) return DMA_Channel3_IRQn;
    if (channel == DMA_CH4) return DMA_Channel4_IRQn;
    if (channel == DMA_CH5) return DMA_Channel5_IRQn;
    if (channel == DMA_CH6) return DMA_Channel6_IRQn;
    if (channel == DMA_CH7) return DMA_Channel7_IRQn;
    if (channel == DMA_CH8) return DMA_Channel8_IRQn;
    return (IRQn_Type)-1;
}

static uint32_t UART_GetDmaTcFlag(DMA_ChannelType* channel)
{
    if (channel == DMA_CH1) return DMA_FLAG_TC1;
    if (channel == DMA_CH2) return DMA_FLAG_TC2;
    if (channel == DMA_CH3) return DMA_FLAG_TC3;
    if (channel == DMA_CH4) return DMA_FLAG_TC4;
    if (channel == DMA_CH5) return DMA_FLAG_TC5;
    if (channel == DMA_CH6) return DMA_FLAG_TC6;
    if (channel == DMA_CH7) return DMA_FLAG_TC7;
    if (channel == DMA_CH8) return DMA_FLAG_TC8;
    return 0u;
}

static void UART_DMA_ServiceTransferComplete(DMA_ChannelType* channel)
{
    uint32_t tc_flag = UART_GetDmaTcFlag(channel);
    eMSP_UART_ENUM u;

    if ((tc_flag == 0u) || (DMA_GetFlagStatus(tc_flag, DMA) == RESET))
    {
        return;
    }

    DMA_ClearFlag(tc_flag, DMA);
    for (u = (eMSP_UART_ENUM)0; u < eMSP_UART_MAX; u++)
    {
        if (gState[u].initialized && (gState[u].rx_dma_ch == channel))
        {
            gState[u].rx_dma_wrap_count++;
            break;
        }
    }
}

static void UART_DMA_GetRxSnapshot(tUartState* s, uint16_t* ndtr, uint32_t* wrap_count)
{
    uint32_t primask;
    uint32_t tc_flag;

    if ((s == NULL) || (ndtr == NULL) || (wrap_count == NULL) ||
        (s->rx_dma_ch == NULL))
    {
        if (ndtr != NULL)
            *ndtr = 0u;
        if (wrap_count != NULL)
            *wrap_count = 0u;
        return;
    }

    primask = __get_PRIMASK();
    tc_flag = UART_GetDmaTcFlag(s->rx_dma_ch);

    __disable_irq();
    do
    {
        UART_DMA_ServiceTransferComplete(s->rx_dma_ch);
        *ndtr = DMA_GetCurrDataCounter(s->rx_dma_ch);
        /* If TC occurred during the NDTR read, count it and take NDTR again. */
    } while ((tc_flag != 0u) && (DMA_GetFlagStatus(tc_flag, DMA) != RESET));
    *wrap_count = s->rx_dma_wrap_count;

    if (primask == 0u)
    {
        __enable_irq();
    }
}

/* RX DMA channels currently assigned by MSP_INIT_LIST.c. */
void DMA_Channel2_IRQHandler(void)
{
    UART_DMA_ServiceTransferComplete(DMA_CH2);
}

void DMA_Channel4_IRQHandler(void)
{
    UART_DMA_ServiceTransferComplete(DMA_CH4);
}

void DMA_Channel6_IRQHandler(void)
{
    UART_DMA_ServiceTransferComplete(DMA_CH6);
}

static void UART_DmaInit(eMSP_UART_ENUM u, bool init);
static void UART_DmaNvicInit(eMSP_UART_ENUM u, bool init);
static void UART_ClkInit(eMSP_UART_ENUM u, bool init);
static void UART_Process(eMSP_UART_ENUM u);

/* ==================================================================================================================
 * RX DMA/ringbuf 紧急重置 (ISR调用,关中断由调用方负责)
 * ================================================================================================================== */

static void UART_RX_EmergencyReset(eMSP_UART_ENUM u)
{
    tUartState* s = &gState[u];

    UART_DmaInit(u, false);
    UART_DmaInit(u, true);
    lwrb_reset(&s->rx_rb);
    s->rx_dma_write_pos = 0;
    s->rx_dma_wrap_count = 0;
    s->rx_dma_last_wrap_count = 0;
    s->rx_last_tick = 0;
}

/* ==================================================================================================================
 * TX 首字节立即发送 (从Process和SendPack复用)
 * ================================================================================================================== */

static void UART_TX_StartFirstByte(eMSP_UART_ENUM u)
{
    tUartState* s = &gState[u];
    const tMSP_UART_LIST* cfg = &cgMSPUARTList[u];

    if (s->tx_busy || s->tx_done)
        return;

    // RE → HIGH (TX mode)
    if (s->re_gpio)
        GPIO_WriteBit(s->re_gpio, s->re_pin_mask, (Bit_OperateType)(!s->re_connect_level));

    s->tx_busy = true;
    s->tx_done = false;
    s->tx_start_tick = gTickMs;
    uint8_t byte;
    if (lwrb_read(&s->tx_rb, &byte, 1) == 0)
    {
        /* Keep the transceiver in receive mode if the queue changed
         * between the caller's non-empty check and this critical section. */
        if (s->re_gpio)
            GPIO_WriteBit(s->re_gpio, s->re_pin_mask, (Bit_OperateType)s->re_connect_level);
        s->tx_busy = false;
        return;
    }
    USART_SendData(cfg->USARTx, byte);
    USART_ConfigInt(cfg->USARTx, USART_INT_TXDE, ENABLE);
}

/* ==================================================================================================================
 * Process回调 (由软件定时器1ms周期驱动)
 * ================================================================================================================== */

void MSP_UART_Process(void)
{
    for (eMSP_UART_ENUM u = (eMSP_UART_ENUM)0; u < eMSP_UART_MAX; u++)
    {
        if (gState[u].initialized)
            UART_Process(u);
    }
}

static void UART_Process(eMSP_UART_ENUM u)
{
    tUartState* s = &gState[u];
    const tMSP_UART_LIST* cfg = &cgMSPUARTList[u];
    uint32_t primask;

    // TX: 启动发送
    if (!s->tx_busy && !s->tx_done && lwrb_get_full(&s->tx_rb) > 0)
    {
        primask = __get_PRIMASK();
        __disable_irq();
        UART_TX_StartFirstByte(u);
        if (primask == 0u)
        {
            __enable_irq();
        }
    }

    // TX: 发送完成,等待RE延时后翻转
    if (s->tx_busy && s->tx_done)
    {
        if ((gTickMs - s->re_delay_tick) >= MSP_UART_RE_DELAY_MS)
        {
            if (s->re_gpio)
                GPIO_WriteBit(s->re_gpio, s->re_pin_mask, (Bit_OperateType)s->re_connect_level);
            s->tx_busy = false;
            s->tx_done = false;
        }
    }

    // TX: 超时看门狗 — 防止TX中断异常导致 tx_busy 永久挂起
    if (s->tx_busy && (gTickMs - s->tx_start_tick) >= MSP_UART_SEND_TIMEOUTMS)
    {
        USART_ConfigInt(cfg->USARTx, USART_INT_TXDE, DISABLE);
        USART_ConfigInt(cfg->USARTx, USART_INT_TXC, DISABLE);
        USART_ClrIntPendingBit(cfg->USARTx, USART_INT_TXC);
        if (s->re_gpio)
            GPIO_WriteBit(s->re_gpio, s->re_pin_mask, (Bit_OperateType)s->re_connect_level);
        s->tx_busy = false;
        s->tx_done = false;
    }

    // RX: 安全重置DMA+ringbuf — ringbuf空, DMA静默, IDLE超时
    if ((cfg->USARTx != NULL) && (s->rx_dma_ch != NULL))
    {
        uint16_t ndtr;
        uint32_t wrap_count;
        uint16_t cur_pos;
        bool had_idle;

        /* Keep the snapshot, idle decision, and optional DMA reset atomic.
         * Otherwise a transfer-complete event can be lost between a raw NDTR
         * read and the reset, dropping one full ring-buffer lap. */
        primask = __get_PRIMASK();
        __disable_irq();
        UART_DMA_GetRxSnapshot(s, &ndtr, &wrap_count);
        had_idle = (s->rx_last_tick != 0u);

        if (ndtr > MSP_UART_BUFSIZE)
        {
            UART_RX_EmergencyReset(u);
        }
        else
        {
            cur_pos = (ndtr == 0u) ? 0u : (uint16_t)(MSP_UART_BUFSIZE - ndtr);

            if (had_idle
                && lwrb_get_full(&s->rx_rb) == 0u
                && wrap_count == s->rx_dma_last_wrap_count
                && cur_pos == s->rx_dma_write_pos
                && (gTickMs - s->rx_last_tick) >= MSP_UART_RX_IDLE_RST_TIMEOUTMS)
            {
                UART_RX_EmergencyReset(u);
            }
        }

        if (primask == 0u)
        {
            __enable_irq();
        }
    }
}

/* ==================================================================================================================
 * UART中断处理
 * ================================================================================================================== */

void MSP_UART_IRQHANDLER(eMSP_UART_ENUM UserUART)
{
    uint16_t usart_status;
    bool idle_pending;

    if ((uint8_t)UserUART >= eMSP_UART_MAX)
    {
        return;
    }

    tUartState* s = &gState[UserUART];
    const tMSP_UART_LIST* cfg = &cgMSPUARTList[UserUART];
    USART_Module* USARTx = cfg->USARTx;

    if (!s->initialized || (USARTx == NULL) || (s->rx_dma_ch == NULL))
    {
        return;
    }

    /*
     * ORE/NE/FE/IDLE are cleared by the hardware-required sequence of one
     * status read followed by one data read. Keep one status snapshot for
     * accounting and IDLE processing; the SDK clear-pending API does not
     * accept these flags and asserts when full parameter checks are enabled.
     */
    usart_status = USARTx->STS;
    idle_pending = ((usart_status & USART_FLAG_IDLEF) != 0u)
                   && ((USARTx->CTRL1 & USART_CTRL1_IDLEIEN) != 0u);
    if ((usart_status & (USART_FLAG_IDLEF | USART_FLAG_PEF | USART_FLAG_OREF |
                         USART_FLAG_NEF | USART_FLAG_FEF)) != 0u)
    {
        (void)USARTx->DAT;
    }

    if ((usart_status & USART_FLAG_OREF) != 0u)
    {
        s->err_ore++;
    }
    if ((usart_status & USART_FLAG_NEF) != 0u)
    {
        s->err_ne++;
    }
    if ((usart_status & USART_FLAG_FEF) != 0u)
    {
        s->err_fe++;
    }

    // IDLE中断 — DMA已接收一帧数据
    if (idle_pending)
    {
        uint16_t ndtr;
        uint16_t cur_pos;
        uint32_t wrap_count;
        uint32_t wraps;
        uint32_t new_bytes = 0u;
        bool rx_valid = true;
        uint32_t primask = __get_PRIMASK();

        /* DMA has a higher NVIC priority than the USART. Keep the complete
         * snapshot-to-ring update atomic so a transfer-complete interrupt
         * cannot change wrap_count between the calculations and assignments. */
        __disable_irq();
        UART_DMA_GetRxSnapshot(s, &ndtr, &wrap_count);

        if (ndtr > MSP_UART_BUFSIZE)
        {
            UART_RX_EmergencyReset(UserUART);
            rx_valid = false;
        }

        if (rx_valid)
        {
            cur_pos = (ndtr == 0u) ? 0u : (uint16_t)(MSP_UART_BUFSIZE - ndtr);
            wraps = wrap_count - s->rx_dma_last_wrap_count;

            if (wraps > 1u)
            {
                UART_RX_EmergencyReset(UserUART);
                rx_valid = false;
            }

            if (rx_valid && (wraps == 0u))
            {
                if (cur_pos < s->rx_dma_write_pos)
                {
                    /* Position moved backwards without a recorded wrap. */
                    UART_RX_EmergencyReset(UserUART);
                    rx_valid = false;
                }
                else
                {
                    new_bytes = (uint32_t)(cur_pos - s->rx_dma_write_pos);
                }
            }
            else if (rx_valid)
            {
                new_bytes = wraps * (uint32_t)MSP_UART_BUFSIZE;
                if (cur_pos >= s->rx_dma_write_pos)
                {
                    new_bytes += (uint32_t)(cur_pos - s->rx_dma_write_pos);
                }
                else
                {
                    new_bytes -= (uint32_t)(s->rx_dma_write_pos - cur_pos);
                }
            }

            if (rx_valid && (new_bytes > lwrb_get_free(&s->rx_rb)))
            {
                UART_RX_EmergencyReset(UserUART);
                rx_valid = false;
            }

            if (rx_valid)
            {
                if (new_bytes > 0u)
                    lwrb_advance(&s->rx_rb, new_bytes);

                s->rx_dma_write_pos = cur_pos;
                s->rx_dma_last_wrap_count = wrap_count;
                s->rx_last_tick = gTickMs;
            }
        }

        if (primask == 0u)
        {
            __enable_irq();
        }
    }

    // TXE中断 — TDR空,填充下一字节
    if (USART_GetIntStatus(USARTx, USART_INT_TXDE) != RESET)
    {
        uint8_t byte;
        if (lwrb_read(&s->tx_rb, &byte, 1) != 0)
        {
            USART_SendData(USARTx, byte);
        }
        else
        {
            USART_ConfigInt(USARTx, USART_INT_TXDE, DISABLE);
            USART_ConfigInt(USARTx, USART_INT_TXC, ENABLE);
        }
    }

    // TC中断 — 最后一个字节移位完成
    if (USART_GetIntStatus(USARTx, USART_INT_TXC) != RESET)
    {
        USART_ClrIntPendingBit(USARTx, USART_INT_TXC);
        USART_ConfigInt(USARTx, USART_INT_TXC, DISABLE);
        s->tx_done = true;
        s->re_delay_tick = gTickMs;
    }

}

/* ==================================================================================================================
 * GPIO初始化
 * ================================================================================================================== */

static void UART_EnableGpioClock(char port)
{
    uint32_t peripheral = 0u;

    if (port == 'A') peripheral = RCC_APB2_PERIPH_GPIOA;
    else if (port == 'B') peripheral = RCC_APB2_PERIPH_GPIOB;
    else if (port == 'C') peripheral = RCC_APB2_PERIPH_GPIOC;
    else if (port == 'D') peripheral = RCC_APB2_PERIPH_GPIOD;

    if (peripheral != 0u)
    {
        RCC_EnableAPB2PeriphClk(peripheral, ENABLE);
    }
}

static void UART_GPIO_Init(eMSP_UART_ENUM u, bool init)
{
    const tMSP_UART_LIST* cfg = &cgMSPUARTList[u];

    if (!init)
    {
        if (cfg->TX_Port != 0)
            MSP_GPIO_InitPort(cfg->TX_Port, cfg->TX_Pin, GPIO_MODE_ANALOG, GPIO_NO_PULL);
        if (cfg->RX_Port != 0)
            MSP_GPIO_InitPort(cfg->RX_Port, cfg->RX_Pin, GPIO_MODE_ANALOG, GPIO_NO_PULL);
        if (cfg->RE_Port != 0)
        {
            GPIO_Module* re_gpio = MSP_GPIO_GetPortBase(cfg->RE_Port);
            uint16_t re_pin_mask = (uint16_t)(1u << cfg->RE_Pin);

            /* Return the transceiver to receive mode before disconnecting the
             * direction pin. This prevents a deinit/reinit gap from leaving
             * the external driver enabled. */
            UART_EnableGpioClock(cfg->RE_Port);
            GPIO_WriteBit(re_gpio, re_pin_mask,
                          (Bit_OperateType)(cfg->RE_ConnectLevel ? 1u : 0u));
            MSP_GPIO_InitPort(cfg->RE_Port, cfg->RE_Pin, GPIO_MODE_ANALOG, GPIO_NO_PULL);
        }
        return;
    }

    /* TX glitch fix: preload high before switching directly to AF. */
    if (cfg->TX_Port != 0)
    {
        /* Keep TX high-impedance while preloading its inactive high level. */
        UART_EnableGpioClock(cfg->TX_Port);
        GPIO_WriteBit(MSP_GPIO_GetPortBase(cfg->TX_Port), (uint16_t)(1u << cfg->TX_Pin), Bit_SET);
    }

    if (cfg->RX_Port != 0)
        MSP_GPIO_Init_Pin(MSP_GPIO_GetPortBase(cfg->RX_Port), (uint16_t)(1u << cfg->RX_Pin), GPIO_MODE_AF_PP, cfg->RX_Pull, cfg->RX_AF);

    // TX切AF
    if (cfg->TX_Port != 0)
        MSP_GPIO_Init_Pin(MSP_GPIO_GetPortBase(cfg->TX_Port), (uint16_t)(1u << cfg->TX_Pin), GPIO_MODE_AF_PP, cfg->TX_Pull, cfg->TX_AF);

    /* RS485 direction: preload the receiver level before enabling output so
     * the transceiver cannot see a spurious transmit pulse during startup. */
    if (cfg->RE_Port != 0)
    {
        GPIO_Module* re_gpio = MSP_GPIO_GetPortBase(cfg->RE_Port);
        uint16_t re_pin_mask = (uint16_t)(1u << cfg->RE_Pin);

        UART_EnableGpioClock(cfg->RE_Port);
        GPIO_WriteBit(re_gpio, re_pin_mask,
                      (Bit_OperateType)(cfg->RE_ConnectLevel ? 1u : 0u));
        MSP_GPIO_Init_Pin(re_gpio, re_pin_mask, GPIO_MODE_OUTPUT_PP, cfg->RE_Pull, GPIO_NO_AF);
    }
}

/* ==================================================================================================================
 * 硬件初始化
 * ================================================================================================================== */

static void UART_ClkInit(eMSP_UART_ENUM u, bool init)
{
    const tMSP_UART_LIST* cfg = &cgMSPUARTList[u];
    // DeInit 无需关RCC时钟（其他外设可能共用同一总线）
    if (!init) return;

    if (cfg->USARTx == USART1)
    {
        RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_USART1, ENABLE);
    }
    else if (cfg->USARTx == USART2)
    {
        RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_USART2, ENABLE);
    }
    else if (cfg->USARTx == USART3)
    {
        RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_USART3, ENABLE);
    }
    else if (cfg->USARTx == UART4)
    {
        RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_UART4, ENABLE);
    }
    else
    {
        RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_UART5, ENABLE);
    }
}

static void UART_ModeInit(eMSP_UART_ENUM u, bool init)
{
    const tMSP_UART_LIST* cfg = &cgMSPUARTList[u];
    USART_InitType USART_InitStructure;

    if (!init)
    {
        USART_DeInit(cfg->USARTx);
        return;
    }

    USART_StructInit(&USART_InitStructure);
    USART_DeInit(cfg->USARTx);
    USART_InitStructure.BaudRate = cfg->BaudRate;
    USART_InitStructure.HardwareFlowControl = USART_HFCTRL_NONE;
    USART_InitStructure.Mode = USART_MODE_RX | USART_MODE_TX;
    USART_InitStructure.Parity = USART_PE_NO;
    USART_InitStructure.StopBits = USART_STPB_1;
    USART_InitStructure.WordLength = USART_WL_8B;
    USART_Init(cfg->USARTx, &USART_InitStructure);
}

static void UART_DmaInit(eMSP_UART_ENUM u, bool init)
{
    const tMSP_UART_LIST* cfg = &cgMSPUARTList[u];
    tUartState* s = &gState[u];
    DMA_InitType DMA_InitStructure;
    uint32_t tc_flag = UART_GetDmaTcFlag(s->rx_dma_ch);

    if (!init)
    {
        DMA_ConfigInt(s->rx_dma_ch, DMA_INT_TXC, DISABLE);
        if (tc_flag != 0u)
        {
            DMA_ClearFlag(tc_flag, DMA);
        }
        DMA_RequestRemap(GetDmaRemapRx(cfg->USARTx), DMA, s->rx_dma_ch, DISABLE);
        DMA_DeInit(s->rx_dma_ch);
        return;
    }

    RCC_EnableAHBPeriphClk(RCC_AHB_PERIPH_DMA, ENABLE);
    DMA_StructInit(&DMA_InitStructure);
    DMA_DeInit(s->rx_dma_ch);
    DMA_InitStructure.PeriphAddr     = (uint32_t)(cfg->USARTx) + 0x04; // USARTx->DAT
    DMA_InitStructure.MemAddr        = (uint32_t)s->rx_buf;
    DMA_InitStructure.Direction      = DMA_DIR_PERIPH_SRC;
    DMA_InitStructure.BufSize        = MSP_UART_BUFSIZE;
    DMA_InitStructure.PeriphInc      = DMA_PERIPH_INC_DISABLE;
    DMA_InitStructure.DMA_MemoryInc  = DMA_MEM_INC_ENABLE;
    DMA_InitStructure.PeriphDataSize = DMA_PERIPH_DATA_SIZE_BYTE;
    DMA_InitStructure.MemDataSize    = DMA_MemoryDataSize_Byte;
    DMA_InitStructure.CircularMode   = DMA_MODE_CIRCULAR;
    DMA_InitStructure.Priority       = DMA_PRIORITY_VERY_HIGH;
    DMA_InitStructure.Mem2Mem        = DMA_M2M_DISABLE;
    DMA_Init(s->rx_dma_ch, &DMA_InitStructure);
    DMA_RequestRemap(GetDmaRemapRx(cfg->USARTx), DMA, s->rx_dma_ch, ENABLE);
    if (tc_flag != 0u)
    {
        DMA_ClearFlag(tc_flag, DMA);
    }
    DMA_ConfigInt(s->rx_dma_ch, DMA_INT_TXC, ENABLE);
    DMA_EnableChannel(s->rx_dma_ch, ENABLE);
}

static void UART_NvicInit(eMSP_UART_ENUM u, bool init)
{
    const tMSP_UART_LIST* cfg = &cgMSPUARTList[u];
    NVIC_InitType NVIC_InitStructure;

    NVIC_InitStructure.NVIC_IRQChannel = UART_GetIRQn(cfg->USARTx);
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = cfg->IRQ_Priority;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0U;
    NVIC_InitStructure.NVIC_IRQChannelCmd = init ? ENABLE : DISABLE;
    NVIC_Init(&NVIC_InitStructure);
}

static void UART_DmaNvicInit(eMSP_UART_ENUM u, bool init)
{
    const tMSP_UART_LIST* cfg = &cgMSPUARTList[u];
    IRQn_Type dma_irq = UART_GetDmaIRQn(cfg->RX_DMA_Ch);
    NVIC_InitType NVIC_InitStructure;

    if ((int32_t)dma_irq < 0)
    {
        return;
    }

    NVIC_InitStructure.NVIC_IRQChannel = dma_irq;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority =
        (cfg->IRQ_Priority > 0u) ? (uint8_t)(cfg->IRQ_Priority - 1u) : 0u;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0U;
    NVIC_InitStructure.NVIC_IRQChannelCmd = init ? ENABLE : DISABLE;
    NVIC_Init(&NVIC_InitStructure);
}

/* ==================================================================================================================
 * 公开API
 * ================================================================================================================== */

void MSP_UART_Init(eMSP_UART_ENUM UserUART)
{
    if (((uint8_t)UserUART >= eMSP_UART_MAX) || gState[UserUART].initialized)
    {
        return;
    }

    const tMSP_UART_LIST* cfg = &cgMSPUARTList[UserUART];
    tUartState* s = &gState[UserUART];

    s->re_gpio = NULL;
    s->re_pin_mask = 0u;
    s->re_connect_level = 0u;

    // 映射IRQ index
    {
        uint8_t hw_index = UART_GetHwIndex(cfg->USARTx);
        if (hw_index < sizeof(gsUART_IRQIndex))
        {
            gsUART_IRQIndex[hw_index] = UserUART;
        }
    }

    // 步骤0: 缓存热路径查找结果
    s->rx_dma_ch = cfg->RX_DMA_Ch;
    if (cfg->RE_Port != 0)
    {
        s->re_gpio = MSP_GPIO_GetPortBase(cfg->RE_Port);
        s->re_pin_mask = (uint16_t)(1u << cfg->RE_Pin);
        s->re_connect_level = cfg->RE_ConnectLevel ? 1u : 0u;
    }

    // 步骤1: TX pin → GPIO OUT HIGH (防止复位后发0x00)
    UART_GPIO_Init(UserUART, true);

    // 步骤2: RCC时钟
    UART_ClkInit(UserUART, true);

    // 步骤3: UART模式配置
    UART_ModeInit(UserUART, true);

    // 步骤4: DMA circular RX
    s->rx_dma_write_pos = 0;
    s->rx_dma_wrap_count = 0;
    s->rx_dma_last_wrap_count = 0;
    UART_DmaInit(UserUART, true);

    // 步骤5: NVIC
    UART_DmaNvicInit(UserUART, true);
    UART_NvicInit(UserUART, true);

    // 步骤6: lwrb初始化
    lwrb_init(&s->rx_rb, s->rx_buf, MSP_UART_BUFSIZE);
    lwrb_init(&s->tx_rb, s->tx_buf, MSP_UART_BUFSIZE);
    s->rx_last_tick = 0;
    s->tx_busy = false;
    s->tx_done = false;
    s->tx_start_tick = 0;
    s->err_ore = 0;
    s->err_fe = 0;
    s->err_ne = 0;

    // 步骤7: 标记已初始化 (Process由main.c软件定时器表gsSTL[]驱动)
    s->initialized = true;

    // 步骤8: 使能UART、DMA接收以及IDLE/错误中断
    USART_EnableDMA(cfg->USARTx, USART_DMAREQ_RX, ENABLE);
    USART_ConfigInt(cfg->USARTx, USART_INT_IDLEF, ENABLE);
    USART_ConfigInt(cfg->USARTx, USART_INT_ERRF, ENABLE);
    USART_Enable(cfg->USARTx, ENABLE);
}

void MSP_UART_DeInit(eMSP_UART_ENUM UserUART)
{
    uint32_t primask;

    if (((uint8_t)UserUART >= eMSP_UART_MAX) || !gState[UserUART].initialized)
    {
        return;
    }

    const tMSP_UART_LIST* cfg = &cgMSPUARTList[UserUART];
    tUartState* s = &gState[UserUART];

    primask = __get_PRIMASK();
    __disable_irq();

    if (s->initialized)
    {
        s->initialized = false;
    }

    USART_Enable(cfg->USARTx, DISABLE);
    USART_EnableDMA(cfg->USARTx, USART_DMAREQ_RX, DISABLE);
    USART_ConfigInt(cfg->USARTx, USART_INT_IDLEF, DISABLE);
    USART_ConfigInt(cfg->USARTx, USART_INT_ERRF, DISABLE);
    USART_ConfigInt(cfg->USARTx, USART_INT_TXDE, DISABLE);
    USART_ConfigInt(cfg->USARTx, USART_INT_TXC, DISABLE);
    UART_DmaNvicInit(UserUART, false);
    UART_DmaInit(UserUART, false);
    UART_NvicInit(UserUART, false);
    UART_ModeInit(UserUART, false);
    UART_GPIO_Init(UserUART, false);

    s->re_gpio = NULL;

    if (gsUART_IRQIndex[0] == UserUART) gsUART_IRQIndex[0] = 0xFF;
    if (gsUART_IRQIndex[1] == UserUART) gsUART_IRQIndex[1] = 0xFF;
    if (gsUART_IRQIndex[2] == UserUART) gsUART_IRQIndex[2] = 0xFF;
    if (gsUART_IRQIndex[3] == UserUART) gsUART_IRQIndex[3] = 0xFF;
    if (gsUART_IRQIndex[4] == UserUART) gsUART_IRQIndex[4] = 0xFF;

    if (primask == 0u)
    {
        __enable_irq();
    }
}

bool MSP_UART_GetPack(eMSP_UART_ENUM uart, uint8_t** ptr1, uint16_t* len1, uint8_t** ptr2, uint16_t* len2, uint32_t timeout_ms)
{
    tUartState* s;
    uint32_t primask;
    uint16_t total;
    uint8_t* p;

    if (((uint8_t)uart >= eMSP_UART_MAX) || (ptr1 == NULL) || (len1 == NULL) ||
        (ptr2 == NULL) || (len2 == NULL))
    {
        return false;
    }

    *ptr1 = NULL;
    *ptr2 = NULL;
    *len1 = 0u;
    *len2 = 0u;

    s = &gState[uart];
    if (!s->initialized)
    {
        return false;
    }

    primask = __get_PRIMASK();
    __disable_irq();
    total = (uint16_t)lwrb_get_full(&s->rx_rb);
    if ((total == 0u) || ((gTickMs - s->rx_last_tick) < timeout_ms))
    {
        if (primask == 0u)
        {
            __enable_irq();
        }
        return false;
    }

    p = (uint8_t*)lwrb_get_linear_block_read_address(&s->rx_rb);
    *len1 = (uint16_t)lwrb_get_linear_block_read_length(&s->rx_rb);
    if (*len1 >= total)
    {
        *ptr1 = p;
        *len1 = total;
    }
    else
    {
        *ptr1 = p;
        *ptr2 = s->rx_buf;
        *len2 = total - *len1;
    }

    if (primask == 0u)
    {
        __enable_irq();
    }
    return true;
}

uint8_t MSP_UART_LinearReadData(uint8_t* ptr1, uint16_t len1, uint8_t* ptr2, uint16_t len2, uint16_t offset)
{
    if ((ptr1 != NULL) && (offset < len1)) {
        return ptr1[offset];
    }
    uint16_t off2 = offset - len1;
    if (ptr2 && off2 < len2) {
        return ptr2[off2];
    }
    return 0; // 越界保护，调用方逻辑有误时不崩溃
}

void MSP_UART_RX_Commit(eMSP_UART_ENUM uart, uint16_t len)
{
    uint32_t primask;

    if (((uint8_t)uart >= eMSP_UART_MAX) || !gState[uart].initialized || (len == 0u))
    {
        return;
    }

    primask = __get_PRIMASK();
    __disable_irq();
    lwrb_skip(&gState[uart].rx_rb, len);
    if (primask == 0u)
    {
        __enable_irq();
    }
}

uint16_t MSP_UART_SendPack(eMSP_UART_ENUM uart, uint8_t* data, uint16_t len)
{
    tUartState* s;
    uint16_t written;
    uint32_t primask;

    if (((uint8_t)uart >= eMSP_UART_MAX) || (data == NULL) || (len == 0u))
    {
        return 0u;
    }

    s = &gState[uart];
    if (!s->initialized)
    {
        return 0u;
    }

    primask = __get_PRIMASK();
    __disable_irq();
    written = (uint16_t)lwrb_write(&s->tx_rb, data, len);
    if (written > 0u)
    {
        if (!s->tx_busy && !s->tx_done)
            UART_TX_StartFirstByte(uart);
    }
    if (primask == 0u)
    {
        __enable_irq();
    }

    return written;
}

uint16_t MSP_UART_SendPack_Atomic(eMSP_UART_ENUM uart, uint8_t* data, uint16_t len)
{
    tUartState* s;
    uint16_t written = 0u;
    uint32_t primask;

    if (((uint8_t)uart >= eMSP_UART_MAX) || (data == NULL) || (len == 0u))
    {
        return 0u;
    }

    s = &gState[uart];
    if (!s->initialized)
    {
        return 0u;
    }

    primask = __get_PRIMASK();
    __disable_irq();
    if (lwrb_get_free(&s->tx_rb) >= len)
    {
        written = (uint16_t)lwrb_write(&s->tx_rb, data, len);
        if ((written == len) && !s->tx_busy && !s->tx_done)
        {
            UART_TX_StartFirstByte(uart);
        }
    }
    if (primask == 0u)
    {
        __enable_irq();
    }

    return (written == len) ? len : 0u;
}

uint16_t MSP_UART_Sendpack_EnqueueData(eMSP_UART_ENUM uart, uint8_t* data, uint16_t len)
{
    uint32_t primask;
    uint16_t written;

    if (((uint8_t)uart >= eMSP_UART_MAX) || (data == NULL) || (len == 0u) ||
        !gState[uart].initialized)
    {
        return 0u;
    }

    primask = __get_PRIMASK();
    __disable_irq();
    written = (uint16_t)lwrb_write(&gState[uart].tx_rb, data, len);
    if (primask == 0u)
    {
        __enable_irq();
    }
    return written;
}

void MSP_UART_StartTx(eMSP_UART_ENUM uart)
{
    tUartState* s;
    uint32_t primask;

    if (((uint8_t)uart >= eMSP_UART_MAX) || !gState[uart].initialized)
    {
        return;
    }

    s = &gState[uart];
    primask = __get_PRIMASK();
    __disable_irq();
    if (lwrb_get_full(&s->tx_rb) > 0)
    {
        if (!s->tx_busy && !s->tx_done)
            UART_TX_StartFirstByte(uart);
    }
    if (primask == 0u)
    {
        __enable_irq();
    }
}

bool MSP_UART_IsTxIdle(eMSP_UART_ENUM uart)
{
    tUartState* s;
    if ((uint8_t)uart >= eMSP_UART_MAX)
    {
        return false;
    }
    s = &gState[uart];
    return s->initialized && !s->tx_busy && !s->tx_done &&
           (lwrb_get_full(&s->tx_rb) == 0u);
}

bool MSP_UART_SendPack_Block(eMSP_UART_ENUM uart, uint8_t* data, uint16_t len, uint32_t timeout_ms)
{
    tUartState* s;
    uint32_t start_tick;

    if (((uint8_t)uart >= eMSP_UART_MAX) || ((data == NULL) && (len > 0u)))
    {
        return false;
    }
    if (len == 0u)
    {
        return true;
    }

    s = &gState[uart];

    if (MSP_UART_SendPack_Atomic(uart, data, len) != len)
    {
        return false;
    }

    start_tick = gTickMs;
    while ((uint32_t)(gTickMs - start_tick) < timeout_ms)
    {
        /* The normal 1 ms scheduler is blocked by this function. */
        UART_Process(uart);
        if (!s->tx_busy && !s->tx_done && lwrb_get_full(&s->tx_rb) == 0)
        {
            return true;
        }
        Delay_ms(1);
    }

    /* TX completion may coincide exactly with the timeout boundary. */
    UART_Process(uart);
    return (!s->tx_busy && !s->tx_done && lwrb_get_full(&s->tx_rb) == 0);
}

/* ==================================================================================================================
 * UART测试模块 — 模式匹配 + 粘包处理 + 成功率统计 (仅 MSP_UART_TEST_ENABLE 时编译)
 * ================================================================================================================== */

#ifdef MSP_UART_TEST_ENABLE

#define UART_TEST_PATTERN    "abcdefghijklmnopqrstuvwxyz"
#define UART_TEST_PAT_LEN    26

static uint8_t  g_test_state;
static uint32_t g_test_rx_bytes;
static uint32_t g_test_match_bytes;

void MSP_UART_TestProcess(void)
{
    uint8_t *ptr1, *ptr2;
    uint16_t len1, len2;

    if (!MSP_UART_GetPack(eMSP_UART_COMM, &ptr1, &len1, &ptr2, &len2, 2))
        return;

    g_test_rx_bytes += len1 + len2;

    const char *pat = UART_TEST_PATTERN;
    uint16_t i;

    for (i = 0; i < len1; i++)
    {
        if (ptr1[i] == (uint8_t)pat[g_test_state])
        {
            if (++g_test_state == UART_TEST_PAT_LEN)
            {
                g_test_match_bytes += UART_TEST_PAT_LEN;
                g_test_state = 0;
            }
        }
        else
        {
            g_test_state = (ptr1[i] == (uint8_t)pat[0]) ? 1 : 0;
        }
    }
    for (i = 0; i < len2; i++)
    {
        if (ptr2[i] == (uint8_t)pat[g_test_state])
        {
            if (++g_test_state == UART_TEST_PAT_LEN)
            {
                g_test_match_bytes += UART_TEST_PAT_LEN;
                g_test_state = 0;
            }
        }
        else
        {
            g_test_state = (ptr2[i] == (uint8_t)pat[0]) ? 1 : 0;
        }
    }

    MSP_UART_RX_Commit(eMSP_UART_COMM, len1 + len2);

    char buf[80];
    uint32_t rate = g_test_rx_bytes ? (g_test_match_bytes * 100 / g_test_rx_bytes) : 0;
    int n = snprintf(buf, sizeof(buf), "Rx:%uB Match:%uB Rate:%u%% ORE:%u FE:%u NE:%u\r\n",
                        (unsigned)g_test_rx_bytes, (unsigned)g_test_match_bytes, (unsigned)rate,
                        (unsigned)gState[eMSP_UART_COMM].err_ore,
                        (unsigned)gState[eMSP_UART_COMM].err_fe,
                        (unsigned)gState[eMSP_UART_COMM].err_ne);
    MSP_UART_SendPack(eMSP_UART_COMM, (uint8_t*)buf, (uint16_t)n);
}

#endif // MSP_UART_TEST_ENABLE

#endif // MSP_USED_MODULE_UART
