/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            MSP_SPI.c
 * @brief           SPI 阻塞模式驱动
 * @details         参考 SDK 例程 SPI_FLASH:
 *                  - 发送前等待 TXE
 *                  - 写 DAT 后等待 RXNE
 *                  - 读 DAT 取回同时完成收发
 *                  全模块不使用 DMA/中断, 仅保留阻塞式收发.
 * @author          zhuyongjun@depower.com.cn
 * @version         V3.00
 * @date            2026-05-14
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#include "MSP_INIT_LIST.h"
#include "ProjectConfig.h"
#include "MSP_GPIO.h"
#include "MSP_SPI.h"

const uint8_t gMspSPI_Ver = (3);

#ifdef MSP_USED_MODULE_SPI

#define DBG_LEVEL DBG_LOG
#define DBG_SECTION_NAME  "MSP_SPI"
#include <rtdbg.h>

#define MSP_SPI_FAST_TIMEOUT_COUNT_PER_MS  (512u)
#define MSP_SPI_CTRL1_DIRECTION_MASK       (SPI_CTRL1_RONLY | SPI_CTRL1_BIDIRMODE | SPI_CTRL1_BIDIROEN)

#ifndef SPI_RNE_FLAG
#define SPI_RNE_FLAG       SPI_I2S_RNE_FLAG
#endif
#ifndef SPI_TE_FLAG
#define SPI_TE_FLAG        SPI_I2S_TE_FLAG
#endif
#ifndef SPI_BUSY_FLAG
#define SPI_BUSY_FLAG      SPI_I2S_BUSY_FLAG
#endif
#ifndef SPI_OVER_FLAG
#define SPI_OVER_FLAG      SPI_I2S_OVER_FLAG
#endif
#ifndef SPI_GetStatus
#define SPI_GetStatus      SPI_I2S_GetStatus
#endif
#ifndef SPI_TransmitData
#define SPI_TransmitData   SPI_I2S_TransmitData
#endif
#ifndef SPI_ReceiveData
#define SPI_ReceiveData    SPI_I2S_ReceiveData
#endif
#ifndef SPI_DeInit
#define SPI_DeInit         SPI_I2S_DeInit
#endif

/**
 * @brief  SPI CS 拉高.
 */
static void MSP_SPI_CS_HIGH(eMSP_SPI_ENUM user_spi)
{
    GPIO_SetBits(MSP_GPIO_GetPortBase(cgMSPSPIList[user_spi].CSPort), MSP_GPIO_PinMaskFromNum(cgMSPSPIList[user_spi].CSPin));
}

/**
 * @brief  SPI CS 拉低.
 */
static void MSP_SPI_CS_LOW(eMSP_SPI_ENUM user_spi)
{
    GPIO_ResetBits(MSP_GPIO_GetPortBase(cgMSPSPIList[user_spi].CSPort), MSP_GPIO_PinMaskFromNum(cgMSPSPIList[user_spi].CSPin));
}

/**
 * @brief   Check whether the SPI resource has a physical MISO pin.
 * @param   user_spi  SPI resource enum.
 * @return  true when MISO is configured.
 */
static bool MSP_SPI_HasMiso(eMSP_SPI_ENUM user_spi)
{
    return (cgMSPSPIList[user_spi].MISOPort != 0);
}

/**
 * @brief   Convert millisecond timeout to compact polling count.
 * @param   timeout_ms API timeout value.
 * @return  Polling loop counter.
 * @note    Fast display transfers avoid sys_gettick() inside byte loops. The counter is only a dead-bus escape path.
 */
static uint32_t MSP_SPI_FastTimeoutCount(uint16_t timeout_ms)
{
    if (timeout_ms == 0u)
    {
        timeout_ms = MSP_SPI_SEND_TIMEOUT;
    }

    return (uint32_t)timeout_ms * MSP_SPI_FAST_TIMEOUT_COUNT_PER_MS;
}

/**
 * @brief   Wait for one raw SPI status condition.
 * @param   spi            SPI register base.
 * @param   flag           Status flag mask.
 * @param   expect_set     1 waits set, 0 waits reset.
 * @param   timeout_count  Polling timeout counter.
 * @return  true when the expected status is observed.
 */
static inline bool MSP_SPI_FastWaitStatus(SPI_Module* spi, uint32_t flag, uint8_t expect_set, uint32_t timeout_count)
{
    while (1)
    {
        uint32_t status = spi->STS & flag;
        if (((expect_set != 0u) && (status != 0u)) || ((expect_set == 0u) && (status == 0u)))
        {
            return true;
        }

        if (timeout_count == 0u)
        {
            return false;
        }
        timeout_count--;
    }
}

/**
 * @brief   Clear receive data produced by previous full-duplex transfers.
 * @param   spi  SPI register base.
 */
static void MSP_SPI_FastDrainRx(SPI_Module* spi)
{
    volatile uint32_t dummy = 0u;

    while ((spi->STS & SPI_RNE_FLAG) != 0u)
    {
        dummy = spi->DAT;
    }

    if ((spi->STS & SPI_OVER_FLAG) != 0u)
    {
        dummy = spi->DAT;
        dummy = spi->STS;
    }

    (void)dummy;
}

/**
 * @brief   Enter raw single-line TX mode for write-only fast transfers.
 * @param   user_spi       SPI resource enum.
 * @param   ctrl1_backup   Saved CTRL1 value.
 * @param   timeout_count  Polling timeout counter.
 * @return  true when the SPI bus is idle and TX-only mode is selected.
 */
static bool MSP_SPI_FastEnterTxOnly(eMSP_SPI_ENUM user_spi, uint32_t* ctrl1_backup, uint32_t timeout_count)
{
    SPI_Module* spi = cgMSPSPIList[user_spi].SPIx;

    if (!MSP_SPI_FastWaitStatus(spi, SPI_BUSY_FLAG, 0u, timeout_count))
    {
        return false;
    }

    MSP_SPI_FastDrainRx(spi);
    *ctrl1_backup = spi->CTRL1;
    SPI_Enable(spi, DISABLE);
    spi->CTRL1 = (spi->CTRL1 & ~MSP_SPI_CTRL1_DIRECTION_MASK) | SPI_DIR_SINGLELINE_TX;
    SPI_Enable(spi, ENABLE);

    return true;
}

/**
 * @brief   Restore SPI CTRL1 after write-only fast transfers.
 * @param   user_spi      SPI resource enum.
 * @param   ctrl1_backup  Saved CTRL1 value.
 */
static void MSP_SPI_FastLeaveTxOnly(eMSP_SPI_ENUM user_spi, uint32_t ctrl1_backup)
{
    SPI_Enable(cgMSPSPIList[user_spi].SPIx, DISABLE);
    cgMSPSPIList[user_spi].SPIx->CTRL1 = ctrl1_backup;
    SPI_Enable(cgMSPSPIList[user_spi].SPIx, ENABLE);
}

/**
 * @brief   Write one byte stream in raw TX-only mode without changing CS.
 * @param   spi            SPI register base.
 * @param   sendbuf        Byte stream to transmit.
 * @param   sendlen        Number of bytes to transmit.
 * @param   timeout_count  Polling timeout counter.
 * @return  true when all bytes are queued and SPI bus becomes idle.
 */
static bool MSP_SPI_FastWriteRaw(SPI_Module* spi, const uint8_t* sendbuf, uint16_t sendlen, uint32_t timeout_count)
{
    uint16_t i;

    for (i = 0u; i < sendlen; i++)
    {
        if (!MSP_SPI_FastWaitStatus(spi, SPI_TE_FLAG, 1u, timeout_count))
        {
            return false;
        }

        spi->DAT = sendbuf[i];
    }

    return MSP_SPI_FastWaitStatus(spi, SPI_BUSY_FLAG, 0u, timeout_count);
}

/**
 * @brief   Write a repeated two-byte pattern in raw TX-only mode without changing CS.
 * @param   spi            SPI register base.
 * @param   byte0          First byte in the repeated pattern.
 * @param   byte1          Second byte in the repeated pattern.
 * @param   repeat         Number of pattern repetitions.
 * @param   timeout_count  Polling timeout counter.
 * @return  true when all bytes are queued and SPI bus becomes idle.
 */
static bool MSP_SPI_FastWriteRepeat2Raw(SPI_Module* spi,
                                        uint8_t byte0,
                                        uint8_t byte1,
                                        uint32_t repeat,
                                        uint32_t timeout_count)
{
    while (repeat > 0u)
    {
        if (!MSP_SPI_FastWaitStatus(spi, SPI_TE_FLAG, 1u, timeout_count))
        {
            return false;
        }
        spi->DAT = byte0;

        if (!MSP_SPI_FastWaitStatus(spi, SPI_TE_FLAG, 1u, timeout_count))
        {
            return false;
        }
        spi->DAT = byte1;

        repeat--;
    }

    return MSP_SPI_FastWaitStatus(spi, SPI_BUSY_FLAG, 0u, timeout_count);
}

/**
 * @brief  等待 SPI 标志位状态.
 * @param  flag        SPI 标志
 * @param  expect_set  1: 等待置位, 0: 等待清零
 * @param  timeout_ms  超时时间
 * @return true 成功, false 超时
 */
static bool MSP_SPI_WaitFlag(eMSP_SPI_ENUM user_spi, uint32_t flag, uint8_t expect_set, uint16_t timeout_ms)
{
    uint32_t start_tick = sys_gettick();

    while (1)
    {
        FlagStatus status = SPI_GetStatus(cgMSPSPIList[user_spi].SPIx, flag);
        if (((expect_set != 0u) && (status != RESET)) || ((expect_set == 0u) && (status == RESET)))
        {
            return true;
        }

        if ((uint32_t)(sys_gettick() - start_tick) >= timeout_ms)
        {
            return false;
        }
    }
}

/**
 * @brief  阻塞收发单字节.
 * @param  tx_byte      待发送字节
 * @param  rx_byte      接收字节输出
 * @param  timeout_ms   超时时间
 * @return true 成功, false 超时
 */
static bool MSP_SPI_TransferByte(eMSP_SPI_ENUM user_spi, uint8_t tx_byte, uint8_t* rx_byte, uint16_t timeout_ms)
{
    SPI_Module* spi = cgMSPSPIList[user_spi].SPIx;

    if (!MSP_SPI_WaitFlag(user_spi, SPI_TE_FLAG, 1u, timeout_ms))
    {
        return false;
    }

    SPI_TransmitData(spi, tx_byte);

    if (!MSP_SPI_WaitFlag(user_spi, SPI_RNE_FLAG, 1u, timeout_ms))
    {
        return false;
    }

    if (rx_byte != NULL)
    {
        *rx_byte = (uint8_t)SPI_ReceiveData(spi);
    }
    else
    {
        (void)SPI_ReceiveData(spi);
    }

    return true;
}

/**
 * @brief  RCC 初始化.
 */
static void MSP_SPI_Init_RCC(eMSP_SPI_ENUM user_spi)
{
    /* GPIO alternate-function routing is clocked separately on N32L406.
     * The known-good BQ project enables AFIO before configuring SPI2 pins;
     * without it PB13/PB14/PB15 may stay in their previous GPIO mode. */
    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_AFIO, ENABLE);

    if (cgMSPSPIList[user_spi].SPIx == SPI1)
    {
        RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_SPI1, ENABLE);
    }
    else
    {
        RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_SPI2, ENABLE);
    }
}

/**
 * @brief  GPIO 初始化/反初始化.
 */
static void MSP_SPI_Init_GPIO(eMSP_SPI_ENUM user_spi, bool init)
{
    GPIO_Module* cs_gpio = MSP_GPIO_GetPortBase(cgMSPSPIList[user_spi].CSPort);
    GPIO_Module* clk_gpio = MSP_GPIO_GetPortBase(cgMSPSPIList[user_spi].CLKPort);
    GPIO_Module* mosi_gpio = MSP_GPIO_GetPortBase(cgMSPSPIList[user_spi].MOSIPort);
    GPIO_Module* miso_gpio = NULL;
    uint16_t cs_pin = MSP_GPIO_PinMaskFromNum(cgMSPSPIList[user_spi].CSPin);
    uint16_t clk_pin = MSP_GPIO_PinMaskFromNum(cgMSPSPIList[user_spi].CLKPin);
    uint16_t mosi_pin = MSP_GPIO_PinMaskFromNum(cgMSPSPIList[user_spi].MOSIPin);
    uint16_t miso_pin = 0u;

    if (MSP_SPI_HasMiso(user_spi))
    {
        miso_gpio = MSP_GPIO_GetPortBase(cgMSPSPIList[user_spi].MISOPort);
        miso_pin = MSP_GPIO_PinMaskFromNum(cgMSPSPIList[user_spi].MISOPin);
    }

    MSP_SPI_CS_HIGH(user_spi);

    if (init)
    {
        MSP_GPIO_Init_Pin(cs_gpio, cs_pin, GPIO_MODE_OUTPUT_PP, GPIO_NO_PULL, GPIO_NO_AF);
        MSP_GPIO_Init_Pin(clk_gpio, clk_pin, GPIO_MODE_AF_PP, GPIO_PULL_UP, cgMSPSPIList[user_spi].CLKAf);
        MSP_GPIO_Init_Pin(mosi_gpio, mosi_pin, GPIO_MODE_AF_PP, GPIO_PULL_UP, cgMSPSPIList[user_spi].MOSIAf);
        if (MSP_SPI_HasMiso(user_spi))
        {
            /* MISO is driven by the slave.  Do not configure it as a
             * push-pull alternate-function output (the previous setting
             * could contend with BQ SDO and make every response invalid). */
            MSP_GPIO_Init_Pin(miso_gpio, miso_pin, GPIO_MODE_INPUT, GPIO_NO_PULL, cgMSPSPIList[user_spi].MISOAf);
        }
    }
    else
    {
        MSP_GPIO_Init_Pin(cs_gpio, cs_pin, GPIO_MODE_OUTPUT_PP, GPIO_NO_PULL, GPIO_NO_AF);
        MSP_GPIO_Init_Pin(clk_gpio, clk_pin, GPIO_MODE_ANALOG, GPIO_NO_PULL, GPIO_NO_AF);
        MSP_GPIO_Init_Pin(mosi_gpio, mosi_pin, GPIO_MODE_ANALOG, GPIO_NO_PULL, GPIO_NO_AF);
        if (MSP_SPI_HasMiso(user_spi))
        {
            MSP_GPIO_Init_Pin(miso_gpio, miso_pin, GPIO_MODE_ANALOG, GPIO_NO_PULL, GPIO_NO_AF);
        }
    }
}

/**
 * @brief  SPI 参数初始化.
 */
static void MSP_SPI_Init_Config(eMSP_SPI_ENUM user_spi)
{
    SPI_InitType spi_init;

    SPI_InitStruct(&spi_init);
    spi_init.DataDirection = MSP_SPI_HasMiso(user_spi) ? SPI_DIR_DOUBLELINE_FULLDUPLEX : SPI_DIR_SINGLELINE_TX;
    spi_init.SpiMode       = SPI_MODE_MASTER;
    spi_init.DataLen       = SPI_DATA_SIZE_8BITS;
    /* BQ7982x uses SPI mode 0.  Keep the original mode-3 setting for the
     * external flash resource, since both devices share this MSP driver. */
    if (user_spi == eMSP_SPI_AFE)
    {
        spi_init.CLKPOL = SPI_CLKPOL_LOW;
        spi_init.CLKPHA = SPI_CLKPHA_FIRST_EDGE;
    }
    else
    {
        spi_init.CLKPOL = SPI_CLKPOL_HIGH;
        spi_init.CLKPHA = SPI_CLKPHA_SECOND_EDGE;
    }
    spi_init.NSS           = SPI_NSS_SOFT;
    spi_init.BaudRatePres  = cgMSPSPIList[user_spi].Prescaler;
    spi_init.FirstBit      = SPI_FB_MSB;
    spi_init.CRCPoly       = 7;

    SPI_Init(cgMSPSPIList[user_spi].SPIx, &spi_init);
}

void MSP_SPI_Init(eMSP_SPI_ENUM user_spi)
{
    MSP_SPI_Init_RCC(user_spi);
    MSP_SPI_Init_GPIO(user_spi, true);
    MSP_SPI_Init_Config(user_spi);
    SPI_Enable(cgMSPSPIList[user_spi].SPIx, ENABLE);
}

void MSP_SPI_DeInit(eMSP_SPI_ENUM user_spi)
{
    SPI_Enable(cgMSPSPIList[user_spi].SPIx, DISABLE);
    SPI_DeInit(cgMSPSPIList[user_spi].SPIx);
    MSP_SPI_Init_GPIO(user_spi, false);
    /* Both SPI peripherals are on APB2 on N32L406. Keep CS driven high;
     * an AFE CS low pulse could otherwise wake the shutdown BQ. */
    RCC_EnableAPB2PeriphClk((cgMSPSPIList[user_spi].SPIx == SPI1) ?
                           RCC_APB2_PERIPH_SPI1 : RCC_APB2_PERIPH_SPI2, DISABLE);
}

bool MSP_SPI_FastWrite(eMSP_SPI_ENUM user_spi, const uint8_t* sendbuf, uint16_t sendlen, uint16_t timeout_ms)
{
    SPI_Module* spi = cgMSPSPIList[user_spi].SPIx;
    uint32_t timeout_count = MSP_SPI_FastTimeoutCount(timeout_ms);
    uint32_t ctrl1_backup;
    bool result;

    if (sendlen == 0u)
    {
        return true;
    }

    if (sendbuf == NULL)
    {
        return false;
    }

    if (!MSP_SPI_FastEnterTxOnly(user_spi, &ctrl1_backup, timeout_count))
    {
        return false;
    }

    MSP_SPI_CS_LOW(user_spi);
    result = MSP_SPI_FastWriteRaw(spi, sendbuf, sendlen, timeout_count);
    MSP_SPI_CS_HIGH(user_spi);

    MSP_SPI_FastLeaveTxOnly(user_spi, ctrl1_backup);

    return result;
}

bool MSP_SPI_FastWriteRepeat2(eMSP_SPI_ENUM user_spi,
                              uint8_t byte0,
                              uint8_t byte1,
                              uint32_t repeat,
                              uint16_t timeout_ms)
{
    SPI_Module* spi = cgMSPSPIList[user_spi].SPIx;
    uint32_t timeout_count = MSP_SPI_FastTimeoutCount(timeout_ms);
    uint32_t ctrl1_backup;
    bool result;

    if (repeat == 0u)
    {
        return true;
    }

    if (!MSP_SPI_FastEnterTxOnly(user_spi, &ctrl1_backup, timeout_count))
    {
        return false;
    }

    MSP_SPI_CS_LOW(user_spi);
    result = MSP_SPI_FastWriteRepeat2Raw(spi, byte0, byte1, repeat, timeout_count);
    MSP_SPI_CS_HIGH(user_spi);

    MSP_SPI_FastLeaveTxOnly(user_spi, ctrl1_backup);

    return result;
}

bool MSP_SPI_Base_Transfer(
    eMSP_SPI_ENUM user_spi,
    uint8_t* sendbuf,
    uint16_t sendlen,
    uint8_t* readbuf,
    uint16_t readlen,
    void (*callback)(void),
    uint16_t timeout_ms,
    uint16_t block_ms
)
{
    uint16_t i;
    uint16_t total_len;
    uint8_t tx_byte;
    uint8_t rx_byte;
    uint32_t start_tick;

    (void)block_ms;

    if ((sendlen > 0u) && (sendbuf == NULL))
    {
        return false;
    }

    if ((readlen > 0u) && (readbuf == NULL))
    {
        return false;
    }

    total_len = (sendlen > readlen) ? sendlen : readlen;
    if (total_len == 0u)
    {
        if (callback != NULL)
        {
            callback();
        }
        return true;
    }

    if (!MSP_SPI_WaitFlag(user_spi, SPI_BUSY_FLAG, 0u, timeout_ms))
    {
        return false;
    }

    MSP_SPI_CS_LOW(user_spi);
    start_tick = sys_gettick();

    for (i = 0; i < total_len; i++)
    {
        tx_byte = (i < sendlen) ? sendbuf[i] : MSP_SPI_DUMMY_BYTE;

        if (!MSP_SPI_TransferByte(user_spi, tx_byte, &rx_byte, timeout_ms))
        {
            MSP_SPI_CS_HIGH(user_spi);
            return false;
        }

        if (i < readlen)
        {
            readbuf[i] = rx_byte;
        }

        if ((uint32_t)(sys_gettick() - start_tick) >= timeout_ms)
        {
            MSP_SPI_CS_HIGH(user_spi);
            return false;
        }
    }

    if (!MSP_SPI_WaitFlag(user_spi, SPI_BUSY_FLAG, 0u, timeout_ms))
    {
        MSP_SPI_CS_HIGH(user_spi);
        return false;
    }

    MSP_SPI_CS_HIGH(user_spi);

    if (callback != NULL)
    {
        callback();
    }

    return true;
}

#endif
