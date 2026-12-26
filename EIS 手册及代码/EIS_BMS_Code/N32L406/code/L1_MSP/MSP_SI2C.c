/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            MSP_SI2C.c
 * @brief           I2C 从机中断模式
 * @details         参考 SDK 例程 I2C_Slave_Int, 提供地址匹配、收发数据、STOP、ACKMISS 事件处理.
 * @attention       协议回调运行在 I2C 中断上下文, 禁止阻塞、打印长日志或访问其他硬件通信外设.
 * @author          zhuyongjun@depower.com.cn
 * @version         V4.00
 * @date            2026-05-14
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#include "ProjectConfig.h"
#include "MSP_INIT_LIST.h"
#include "MSP_GPIO.h"
#include "MSP_SI2C.h"
#include <string.h>

#define DBG_LEVEL DBG_WARNING
#define DBG_SECTION_NAME  "SI2C"
#include <rtdbg.h>

const uint8_t gMspSI2C_Ver = (4);

#ifdef MSP_USED_MODULE_SI2C

#ifndef MSP_SI2C_BUF_SIZE
#define MSP_SI2C_BUF_SIZE 256u
#endif

#ifndef MSP_SI2C_COMM_TIMEOUT_MS
#define MSP_SI2C_COMM_TIMEOUT_MS 1000u
#endif

#define MSP_SI2C_COMM_IDLE  0u
#define MSP_SI2C_COMM_READ  1u
#define MSP_SI2C_COMM_WRITE 2u
#define MSP_SI2C_DUMMY_BYTE 0xFFu

typedef struct
{
    uint8_t rx_buf[MSP_SI2C_BUF_SIZE];
    uint8_t tx_buf[MSP_SI2C_BUF_SIZE];
    volatile uint16_t rx_cnt;
    volatile uint16_t tx_cnt;
    volatile uint16_t tx_len;
    volatile uint8_t active;
    volatile uint8_t comm_type;
    uint8_t own_addr;
    uint32_t comm_tick;
    uint32_t err_cnt;
    tMSP_SI2C_RxDoneHook_t rx_done;
    tMSP_SI2C_TxPrepareHook_t tx_prepare;
    void* user_ctx;
} tMSP_SI2C_Run_t;

static tMSP_SI2C_Run_t gsSI2C[eMSP_SI2C_Max] = {0};

__attribute__((weak)) void MSP_SI2C_RX_GetPackHook(uint8_t UserSI2C)
{
    (void)UserSI2C;
}

__attribute__((weak)) void MSP_SI2C_TX_FirstSendHook(uint8_t UserSI2C)
{
    (void)UserSI2C;
}

/**
 * @brief  检查从机枚举是否有效.
 */
static uint8_t MSP_SI2C_IsValidBus(eMSP_SI2C_ENUM bus)
{
    return (bus < eMSP_SI2C_Max);
}

/**
 * @brief  获取从机 EV IRQn.
 */
static IRQn_Type MSP_SI2C_GetEvIrq(I2C_Module* I2Cx)
{
    return (I2Cx == I2C1) ? I2C1_EV_IRQn : I2C2_EV_IRQn;
}

/**
 * @brief  获取从机 ER IRQn.
 */
static IRQn_Type MSP_SI2C_GetErIrq(I2C_Module* I2Cx)
{
    return (I2Cx == I2C1) ? I2C1_ER_IRQn : I2C2_ER_IRQn;
}

/**
 * @brief  配置从机 EV/ER 中断.
 */
static void MSP_SI2C_ConfigNVIC(IRQn_Type irq, uint8_t priority, FunctionalState cmd)
{
    NVIC_InitType nvic;

    nvic.NVIC_IRQChannel = irq;
    nvic.NVIC_IRQChannelPreemptionPriority = priority;
    nvic.NVIC_IRQChannelSubPriority = 0U;
    nvic.NVIC_IRQChannelCmd = cmd;
    NVIC_Init(&nvic);
}

/**
 * @brief  配置 I2C 从机 GPIO.
 */
static void MSP_SI2C_ConfigGPIO(const tMSP_SI2C_LIST* p, uint8_t init)
{
    GPIO_Module* scl_gpio = MSP_GPIO_GetPortBase(p->SclPort);
    GPIO_Module* sda_gpio = MSP_GPIO_GetPortBase(p->SdaPort);
    uint16_t scl_pin = MSP_GPIO_PinMaskFromNum(p->SclPin);
    uint16_t sda_pin = MSP_GPIO_PinMaskFromNum(p->SdaPin);

    if (init != 0u)
    {
        scl_gpio->POD |= scl_pin;
        sda_gpio->POD |= sda_pin;
        MSP_GPIO_Init_Pin(scl_gpio, scl_pin, GPIO_MODE_AF_OD, GPIO_PULL_UP, p->SclAf);
        MSP_GPIO_Init_Pin(sda_gpio, sda_pin, GPIO_MODE_AF_OD, GPIO_PULL_UP, p->SdaAf);
    }
    else
    {
        MSP_GPIO_Init_Pin(scl_gpio, scl_pin, GPIO_MODE_ANALOG, GPIO_NO_PULL, GPIO_NO_AF);
        MSP_GPIO_Init_Pin(sda_gpio, sda_pin, GPIO_MODE_ANALOG, GPIO_NO_PULL, GPIO_NO_AF);
    }
}

/**
 * @brief  开启 I2C 外设时钟.
 */
static void MSP_SI2C_EnableClock(I2C_Module* I2Cx)
{
    if (I2Cx == I2C1)
    {
        RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_I2C1, ENABLE);
    }
    else
    {
        RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_I2C2, ENABLE);
    }
}

/**
 * @brief  记录当前 I2C 事务活动时间.
 */
static void MSP_SI2C_RecordActivity(eMSP_SI2C_ENUM bus, uint8_t type)
{
    gsSI2C[bus].comm_tick = sys_gettick();
    gsSI2C[bus].comm_type = type;
}

/**
 * @brief  清空当前 I2C 事务活动状态.
 */
static void MSP_SI2C_ClearActivity(eMSP_SI2C_ENUM bus)
{
    gsSI2C[bus].comm_tick = 0;
    gsSI2C[bus].comm_type = MSP_SI2C_COMM_IDLE;
}

/**
 * @brief  读出一个 I2C 数据字节并写入 RX buffer.
 */
static void MSP_SI2C_StoreRxByte(eMSP_SI2C_ENUM bus)
{
    const tMSP_SI2C_LIST* p = &cgMSPSI2CList[bus];
    uint8_t data = p->I2Cx->DAT;

    if (gsSI2C[bus].rx_cnt < MSP_SI2C_BUF_SIZE)
    {
        gsSI2C[bus].rx_buf[gsSI2C[bus].rx_cnt] = data;
        gsSI2C[bus].rx_cnt++;
    }
    else
    {
        gsSI2C[bus].err_cnt++;
    }
}

/**
 * @brief  输出下一个 TX 字节.
 */
static void MSP_SI2C_SendNextByte(eMSP_SI2C_ENUM bus)
{
    const tMSP_SI2C_LIST* p = &cgMSPSI2CList[bus];
    uint8_t data = MSP_SI2C_DUMMY_BYTE;

    if (gsSI2C[bus].tx_cnt < gsSI2C[bus].tx_len)
    {
        data = gsSI2C[bus].tx_buf[gsSI2C[bus].tx_cnt];
        gsSI2C[bus].tx_cnt++;
    }

    p->I2Cx->DAT = data;
}

/**
 * @brief  收包完成处理.
 */
static void MSP_SI2C_FinishRx(eMSP_SI2C_ENUM bus)
{
    if (gsSI2C[bus].rx_cnt == 0u)
    {
        MSP_SI2C_ClearActivity(bus);
        return;
    }

    MSP_SI2C_ClearActivity(bus);

    if (gsSI2C[bus].rx_done != NULL)
    {
        gsSI2C[bus].rx_done(bus, gsSI2C[bus].user_ctx);
    }
    else
    {
        MSP_SI2C_RX_GetPackHook((uint8_t)bus);
    }
}

void MSP_SI2C_RegisterHook(eMSP_SI2C_ENUM bus,
                           tMSP_SI2C_RxDoneHook_t rx_done,
                           tMSP_SI2C_TxPrepareHook_t tx_prepare,
                           void* user_ctx)
{
    if (!MSP_SI2C_IsValidBus(bus))
    {
        return;
    }

    gsSI2C[bus].rx_done = rx_done;
    gsSI2C[bus].tx_prepare = tx_prepare;
    gsSI2C[bus].user_ctx = user_ctx;
}

void MSP_SI2C_SetSlaveAddr(eMSP_SI2C_ENUM bus, uint8_t addr)
{
    if (!MSP_SI2C_IsValidBus(bus))
    {
        return;
    }

    gsSI2C[bus].own_addr = addr;
}

void MSP_SI2C_Init(eMSP_SI2C_ENUM bus)
{
    const tMSP_SI2C_LIST* p;
    I2C_InitType cfg;

    if (!MSP_SI2C_IsValidBus(bus))
    {
        return;
    }

    p = &cgMSPSI2CList[bus];
    MSP_SI2C_EnableClock(p->I2Cx);

    I2C_ConfigInt(p->I2Cx, I2C_INT_EVENT | I2C_INT_BUF | I2C_INT_ERR, DISABLE);
    I2C_DeInit(p->I2Cx);
    MSP_SI2C_ConfigGPIO(p, 1u);

    I2C_InitStruct(&cfg);
    cfg.BusMode = I2C_BUSMODE_I2C;
    cfg.FmDutyCycle = I2C_FMDUTYCYCLE_2;
    cfg.OwnAddr1 = (gsSI2C[bus].own_addr != 0u) ? gsSI2C[bus].own_addr : p->OwnAddr;
    cfg.AckEnable = I2C_ACKEN;
    cfg.AddrMode = I2C_ADDR_MODE_7BIT;
    cfg.ClkSpeed = p->BaudRate;
    I2C_Init(p->I2Cx, &cfg);
#ifdef I2C_TIMEOUT_LOW
    I2C_EnableTimeoutDetect(p->I2Cx, I2C_TIMEOUT_LOW, DISABLE);
#endif

    MSP_SI2C_ConfigNVIC(MSP_SI2C_GetEvIrq(p->I2Cx), p->EV_Priority, ENABLE);
    MSP_SI2C_ConfigNVIC(MSP_SI2C_GetErIrq(p->I2Cx), p->ER_Priority, ENABLE);

    gsSI2C[bus].rx_cnt = 0;
    gsSI2C[bus].tx_cnt = 0;
    gsSI2C[bus].tx_len = 0;
    gsSI2C[bus].active = 1;
    MSP_SI2C_ClearActivity(bus);

    I2C_ConfigInt(p->I2Cx, I2C_INT_EVENT | I2C_INT_BUF | I2C_INT_ERR, ENABLE);
    I2C_Enable(p->I2Cx, ENABLE);
    LOG_I("SI2C%d init OK, addr=0x%02X", bus, cfg.OwnAddr1);
}

void MSP_SI2C_DeInit(eMSP_SI2C_ENUM bus)
{
    const tMSP_SI2C_LIST* p;

    if (!MSP_SI2C_IsValidBus(bus))
    {
        return;
    }

    p = &cgMSPSI2CList[bus];
    I2C_ConfigInt(p->I2Cx, I2C_INT_EVENT | I2C_INT_BUF | I2C_INT_ERR, DISABLE);
    MSP_SI2C_ConfigNVIC(MSP_SI2C_GetEvIrq(p->I2Cx), p->EV_Priority, DISABLE);
    MSP_SI2C_ConfigNVIC(MSP_SI2C_GetErIrq(p->I2Cx), p->ER_Priority, DISABLE);
    I2C_DeInit(p->I2Cx);
    MSP_SI2C_ConfigGPIO(p, 0u);

    gsSI2C[bus].active = 0;
    gsSI2C[bus].rx_cnt = 0;
    gsSI2C[bus].tx_cnt = 0;
    gsSI2C[bus].tx_len = 0;
    MSP_SI2C_ClearActivity(bus);
}

void MSP_SI2C_Process(void)
{
    eMSP_SI2C_ENUM bus;

    for (bus = (eMSP_SI2C_ENUM)0; bus < eMSP_SI2C_Max; bus++)
    {
        if ((gsSI2C[bus].active == 0u) || (gsSI2C[bus].comm_type == MSP_SI2C_COMM_IDLE))
        {
            continue;
        }

        if ((uint32_t)(sys_gettick() - gsSI2C[bus].comm_tick) > MSP_SI2C_COMM_TIMEOUT_MS)
        {
            LOG_W("SI2C%d timeout reset, type=%d", bus, gsSI2C[bus].comm_type);
            gsSI2C[bus].err_cnt++;
            MSP_SI2C_DeInit(bus);
            MSP_SI2C_Init(bus);
        }
    }
}

void MSP_SI2C_EV_IRQHandler(uint8_t idx)
{
    eMSP_SI2C_ENUM bus = (eMSP_SI2C_ENUM)idx;
    const tMSP_SI2C_LIST* p;
    uint32_t last_event;

    if (!MSP_SI2C_IsValidBus(bus))
    {
        return;
    }

    p = &cgMSPSI2CList[bus];
    last_event = I2C_GetLastEvent(p->I2Cx);

    if ((last_event & I2C_ROLE_MASTER) == I2C_ROLE_MASTER)
    {
        return;
    }

    switch (last_event)
    {
        case I2C_EVT_SLAVE_RECV_ADDR_MATCHED:
            MSP_SI2C_RecordActivity(bus, MSP_SI2C_COMM_WRITE);
            gsSI2C[bus].rx_cnt = 0;
            break;

        case I2C_EVT_SLAVE_SEND_ADDR_MATCHED:
            MSP_SI2C_RecordActivity(bus, MSP_SI2C_COMM_READ);
            gsSI2C[bus].tx_cnt = 0;
            gsSI2C[bus].tx_len = 0;

            if (gsSI2C[bus].tx_prepare != NULL)
            {
                gsSI2C[bus].tx_prepare(bus, gsSI2C[bus].user_ctx);
            }
            else
            {
                MSP_SI2C_TX_FirstSendHook((uint8_t)bus);
            }

            MSP_SI2C_SendNextByte(bus);
            break;

        case I2C_EVT_SLAVE_DATA_SENDING:
            MSP_SI2C_RecordActivity(bus, MSP_SI2C_COMM_READ);
            break;

        case I2C_EVT_SLAVE_DATA_SENDED:
            MSP_SI2C_RecordActivity(bus, MSP_SI2C_COMM_READ);
            MSP_SI2C_SendNextByte(bus);
            break;

        case I2C_EVT_SLAVE_DATA_RECVD:
            MSP_SI2C_RecordActivity(bus, MSP_SI2C_COMM_WRITE);
            MSP_SI2C_StoreRxByte(bus);
            break;

        case I2C_EVT_SLAVE_STOP_RECVD:
            I2C_Enable(p->I2Cx, ENABLE);
            MSP_SI2C_FinishRx(bus);
            break;

        case 0x00050:
        case 0x20054:
            MSP_SI2C_RecordActivity(bus, MSP_SI2C_COMM_WRITE);
            MSP_SI2C_StoreRxByte(bus);
            I2C_Enable(p->I2Cx, ENABLE);
            MSP_SI2C_FinishRx(bus);
            break;

        default:
            if ((last_event & I2C_STS1_RXDATNE) != 0u)
            {
                MSP_SI2C_RecordActivity(bus, MSP_SI2C_COMM_WRITE);
                MSP_SI2C_StoreRxByte(bus);
            }

            if ((last_event & I2C_STS1_STOPF) != 0u)
            {
                I2C_Enable(p->I2Cx, ENABLE);
                MSP_SI2C_FinishRx(bus);
            }
            else
            {
                I2C_Enable(p->I2Cx, ENABLE);
            }
            break;
    }
}

void MSP_SI2C_ER_IRQHandler(uint8_t idx)
{
    eMSP_SI2C_ENUM bus = (eMSP_SI2C_ENUM)idx;
    const tMSP_SI2C_LIST* p;
    uint32_t last_event;

    if (!MSP_SI2C_IsValidBus(bus))
    {
        return;
    }

    p = &cgMSPSI2CList[bus];
    last_event = I2C_GetLastEvent(p->I2Cx);

    if (last_event == I2C_EVT_SLAVE_ACK_MISS)
    {
        I2C_ClrFlag(p->I2Cx, I2C_FLAG_ACKFAIL);
        MSP_SI2C_ClearActivity(bus);
        return;
    }

    if (I2C_GetIntStatus(p->I2Cx, I2C_INT_ACKFAIL) != RESET)
    {
        I2C_ClrIntPendingBit(p->I2Cx, I2C_INT_ACKFAIL);
    }

    if (I2C_GetIntStatus(p->I2Cx, I2C_INT_BUSERR) != RESET)
    {
        I2C_ClrIntPendingBit(p->I2Cx, I2C_INT_BUSERR);
    }

    if (I2C_GetIntStatus(p->I2Cx, I2C_INT_ARLOST) != RESET)
    {
        I2C_ClrIntPendingBit(p->I2Cx, I2C_INT_ARLOST);
    }

    if (I2C_GetIntStatus(p->I2Cx, I2C_INT_OVERRUN) != RESET)
    {
        I2C_ClrIntPendingBit(p->I2Cx, I2C_INT_OVERRUN);
    }

    gsSI2C[bus].err_cnt++;
    I2C_Enable(p->I2Cx, ENABLE);
}

uint16_t MSP_SI2C_RX_GetLen(eMSP_SI2C_ENUM bus)
{
    if (!MSP_SI2C_IsValidBus(bus))
    {
        return 0;
    }

    return gsSI2C[bus].rx_cnt;
}

uint8_t* MSP_SI2C_RX_GetData(eMSP_SI2C_ENUM bus)
{
    if (!MSP_SI2C_IsValidBus(bus))
    {
        return NULL;
    }

    return gsSI2C[bus].rx_buf;
}

void MSP_SI2C_TX_SetData(eMSP_SI2C_ENUM bus, const uint8_t* buf, uint16_t len)
{
    if ((!MSP_SI2C_IsValidBus(bus)) || (buf == NULL))
    {
        return;
    }

    if (len > MSP_SI2C_BUF_SIZE)
    {
        len = MSP_SI2C_BUF_SIZE;
    }

    memcpy(gsSI2C[bus].tx_buf, buf, len);
    gsSI2C[bus].tx_len = len;
    gsSI2C[bus].tx_cnt = 0;
}

uint8_t MSP_SI2C_TX_GetRegAddr(eMSP_SI2C_ENUM bus)
{
    if ((!MSP_SI2C_IsValidBus(bus)) || (gsSI2C[bus].rx_cnt == 0u))
    {
        return 0;
    }

    return gsSI2C[bus].rx_buf[0];
}

#endif
