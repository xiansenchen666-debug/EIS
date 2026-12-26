/*
 *  @file bq798xx.c
 *
 *  @author Vince Toledo - Texas Instruments Inc.
 *  @date February 2020
 *  @version 1.2
 *  @note Built with CCS for Hercules Version: 8.1.0.00011
 *  @note Built for TMS570LS1224 (LAUNCH XL2)
 */

/*
* Copyright (C) 2011-2022 Texas Instruments Incorporated - www.ti.com
*
*
*  Redistribution and use in source and binary forms, with or without
*  modification, are permitted provided that the following conditions
*  are met:
*
*    Redistributions of source code must retain the above copyright
*    notice, this list of conditions and the following disclaimer.
*
*    Redistributions in binary form must reproduce the above copyright
*    notice, this list of conditions and the following disclaimer in the
*    documentation and/or other materials provided with the
*    distribution.
*
*    Neither the name of Texas Instruments Incorporated nor the names of
*    its contributors may be used to endorse or promote products derived
*    from this software without specific prior written permission.
*
*  THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
*  "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
*  LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
*  A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
*  OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
*  SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
*  LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
*  DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
*  THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
*  (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
*  OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*
*/

#include "bsp_bq7982x.h"
#include "MSP_GPIO.h"
#include "MSP_SPI.h"
#include "main.h" // For DEVICE_DELAY_US
#include "ProjectConfig.h"

#include <stdbool.h>

/*
 * BQ7982X 底层通信链路说明
 * ========================
 * 本文件负责把上层的 BQ 寄存器读写请求转换成芯片串行帧：
 *
 *   SSP_EIS / SSP_BQ7982X_MONITOR
 *       -> BSP_BQ7982X_APP.c（寄存器配置、采样及计算）
 *       -> WriteReg / ReadReg（本文件）
 *       -> WriteFrame / ReadFrameReq / Receive_TO
 *       -> BQ_SPI_TxRx
 *       -> MSP_SPI 与 N32 SPI 外设
 *
 * 本层同时负责 WAKE 脉冲、CRC16、响应长度、设备地址和寄存器地址校验。
 * 任一步失败都会向上返回错误，避免上层把旧缓冲区或残缺帧当作有效采样。
 */


uint8_t bReturn = 0;
int bRes = 0;
// bBuf 保存拆分后的寄存器数据；pFrame 保存当前待发送的完整 BQ 帧。
uint8_t bBuf[8];    // 最多 8 字节的寄存器数据拆分缓冲区。
uint8_t pFrame[64]; // 当前待发送的完整 BQ 协议帧。
uint16_t wCRC = 0;

#define BQ_SPI_DEFAULT_TIMEOUT_COUNT (5000u)
#define BQ_SPI_RX_DRAIN_LIMIT         (4u)

static void BQ_GPIO_Init(GPIO_Module* GPIOx, uint16_t Pin, GPIO_ModeType Mode)
{
    // BQ 唤醒引脚的轻量封装；具体 GPIO 寄存器操作仍由 MSP 层实现。
    MSP_GPIO_Init_Pin(GPIOx, Pin, Mode, GPIO_No_Pull, GPIO_NO_AF);
}

static void BQ_GPIO_Write(GPIO_Module* GPIOx, uint16_t Pin, uint8_t Val)
{
    // 将 BQ 时序所需的逻辑 0/1 映射为 GPIO 复位/置位。
    GPIO_WriteBit(GPIOx, Pin, (Val != 0u) ? Bit_SET : Bit_RESET);
}

/*
 * N32 clears SPI OVR only after a DAT read followed by an STS read.  A
 * timed-out transfer may also leave its response in DAT; discard both before
 * starting another byte so that an old response cannot be returned as new
 * data.
 */
static bool BQ_SPI_DrainRx(SPI_Module* SPIx)
{
    /* 清理 SPI 接收残留和 OVR。N32 必须依次读取 DAT、STS 才能清 OVR；
     * 超时后也可能留下旧字节，所以新事务开始前必须排空。 */
    volatile uint16_t discarded = 0u;
    uint8_t remaining = BQ_SPI_RX_DRAIN_LIMIT;

    if (SPIx == NULL) {
        return false;
    }

    while ((SPI_I2S_GetStatus(SPIx, SPI_I2S_RNE_FLAG) != RESET) &&
           (remaining > 0u)) {
        discarded = SPI_I2S_ReceiveData(SPIx);
        --remaining;
    }

    if (SPI_I2S_GetStatus(SPIx, SPI_I2S_OVER_FLAG) != RESET) {
        discarded = SPI_I2S_ReceiveData(SPIx);
        (void)SPI_I2S_GetStatus(SPIx, SPI_I2S_OVER_FLAG);
    }

    (void)discarded;
    return ((SPI_I2S_GetStatus(SPIx, SPI_I2S_RNE_FLAG) == RESET) &&
            (SPI_I2S_GetStatus(SPIx, SPI_I2S_OVER_FLAG) == RESET));
}

/* Wait for a previous frame to finish before touching its receive state. */
static bool BQ_SPI_PrepareTransfer(SPI_Module* SPIx, uint32_t timeout_count)
{
    // 等待上一个字节发送结束，再清理接收状态，建立干净的传输起点。
    uint32_t remaining;

    if (SPIx == NULL) {
        return false;
    }
    if (timeout_count == 0u) {
        timeout_count = BQ_SPI_DEFAULT_TIMEOUT_COUNT;
    }

    remaining = timeout_count;
    while (SPI_I2S_GetStatus(SPIx, SPI_I2S_BUSY_FLAG) != RESET) {
        if (remaining == 0u) {
            return false;
        }
        --remaining;
    }

    return BQ_SPI_DrainRx(SPIx);
}

static bool BQ_SPI_TxRx(
    SPI_Module* SPIx, uint8_t TxData, uint8_t* RxData,
    uint32_t timeout_count)
{
    /* 完成一个 SPI 全双工字节：等待可发送 -> 写 DAT -> 等待接收 -> 读 DAT。
     * 每个等待都有计数超时，任何 OVR 或超时都会使整帧失败。 */
    uint32_t remaining;

    if (SPIx == NULL || RxData == NULL) {
        return false;
    }
    if (timeout_count == 0u) {
        timeout_count = BQ_SPI_DEFAULT_TIMEOUT_COUNT;
    }

    if (!BQ_SPI_PrepareTransfer(SPIx, timeout_count)) {
        return false;
    }

    remaining = timeout_count;
    while (SPI_I2S_GetStatus(SPIx, SPI_I2S_TE_FLAG) == RESET) {
        if (remaining == 0u) {
            (void)BQ_SPI_PrepareTransfer(SPIx, timeout_count);
            return false;
        }
        --remaining;
    }

    SPI_I2S_TransmitData(SPIx, TxData);

    remaining = timeout_count;
    while (SPI_I2S_GetStatus(SPIx, SPI_I2S_RNE_FLAG) == RESET) {
        if (remaining == 0u) {
            /* Let a just-completed byte settle, then discard it. */
            (void)BQ_SPI_PrepareTransfer(SPIx, timeout_count);
            return false;
        }
        --remaining;
    }

    if (SPI_I2S_GetStatus(SPIx, SPI_I2S_OVER_FLAG) != RESET) {
        (void)BQ_SPI_DrainRx(SPIx);
        return false;
    }

    *RxData = (uint8_t)SPI_I2S_ReceiveData(SPIx);
    return true;
}

/* 中文说明：初始化 nPCS、PSCLK、PSDI 三根 BQ 唤醒引脚。
 * 先预装空闲电平再切换输出方向，避免上电初始化产生误唤醒毛刺。 */
void Wake798XX_PingInit(void)
{
    // 先把 nPCS 输出锁存器置高，防止初始化毛刺。
    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOB, ENABLE);
	BQ_GPIO_Write(MSP_WAKE_NPCS_PORT, MSP_WAKE_NPCS_PIN, 1);

    // 初始化三根唤醒引脚为推挽输出。
    BQ_GPIO_Init(MSP_WAKE_NPCS_PORT,  MSP_WAKE_NPCS_PIN,  GPIO_Mode_Out_PP);
    BQ_GPIO_Init(MSP_WAKE_PSCLK_PORT, MSP_WAKE_PSCLK_PIN, GPIO_Mode_Out_PP);
    BQ_GPIO_Init(MSP_WAKE_PSDI_PORT,  MSP_WAKE_PSDI_PIN,  GPIO_Mode_Out_PP);

    // 恢复默认空闲状态。
    BQ_GPIO_Write(MSP_WAKE_NPCS_PORT,  MSP_WAKE_NPCS_PIN, 1);
    BQ_GPIO_Write(MSP_WAKE_PSCLK_PORT, MSP_WAKE_PSCLK_PIN, 0);
    BQ_GPIO_Write(MSP_WAKE_PSDI_PORT,  MSP_WAKE_PSDI_PIN,  0);
}

/* 中文说明：产生完整 WAKE ping。PSCLK/PSDI 保持低，nPCS 拉低约 6 ms
 * 后释放；后续 135 ms 等待由 SSP_EIS 唤醒状态机完成。 */
void Wake798XX(void) {
    /* PSCLK = 0 */
    BQ_GPIO_Write(MSP_WAKE_PSCLK_PORT, MSP_WAKE_PSCLK_PIN, 0);
    /* PSDI = 0 */
    BQ_GPIO_Write(MSP_WAKE_PSDI_PORT, MSP_WAKE_PSDI_PIN, 0);
    // nPCS 拉低开始 WAKE 脉冲。
    BQ_GPIO_Write(MSP_WAKE_NPCS_PORT, MSP_WAKE_NPCS_PIN, 0);
    // 保持 6 ms。
    DEVICE_DELAY_US(6000);
    // nPCS 拉高结束 WAKE 脉冲。
    BQ_GPIO_Write(MSP_WAKE_NPCS_PORT, MSP_WAKE_NPCS_PIN, 1);
}

/* 中文说明：产生 SLEEP-WAKE ping。nPCS 低脉冲约 1 ms，用于将处于
 * Sleep 的 BQ 唤醒，后续初始化和校验仍由 SSP_EIS 继续执行。 */
void SleepWake798XX(void) {
    /* PSCLK = 0 */
    BQ_GPIO_Write(MSP_WAKE_PSCLK_PORT, MSP_WAKE_PSCLK_PIN, 0);
    /* PSDI = 0 */
    BQ_GPIO_Write(MSP_WAKE_PSDI_PORT, MSP_WAKE_PSDI_PIN, 0);
    // nPCS 拉低开始短唤醒脉冲。
    BQ_GPIO_Write(MSP_WAKE_NPCS_PORT, MSP_WAKE_NPCS_PIN, 0);
    DEVICE_DELAY_US(1000); // SLEEP-WAKE 有效低脉冲范围为 0.5～1.5 ms。
    // nPCS 拉高结束短唤醒脉冲。
    BQ_GPIO_Write(MSP_WAKE_NPCS_PORT, MSP_WAKE_NPCS_PIN, 1);
}

//************************
// BQ 寄存器读写函数。
//************************

/* 中文说明：寄存器写入口。把 1～8 字节的 dwData 按高字节在前拆入
 * bBuf，再调用 WriteFrame 追加控制字、地址和 CRC。成功返回发送帧长，
 * 参数非法或 SPI 失败返回 -1。 */
int WriteReg(uint8_t bID, uint16_t wAddr, uint64_t dwData, uint8_t bLen, uint8_t bWriteType) 
{
    // 参数包括设备地址、寄存器地址、数据值、有效长度和单播/广播类型。
    if ((bLen == 0u) || (bLen > sizeof(bBuf)) ||
        ((bWriteType != FRMWRT_SGL_W) &&
         (bWriteType != FRMWRT_ALL_W)) ||
        ((bWriteType == FRMWRT_SGL_W) && (bID >= TOTALBOARDS))) {
        return -1;
    }

    bRes = 0;
    memset(bBuf,0,sizeof(bBuf));
    // BQ 连续寄存器写使用高字节在前，因此按有效长度从高位向低位拆分。
    switch (bLen) {
    case 1:
        bBuf[0] = dwData & 0x00000000000000FF;
        bRes = WriteFrame(bID, wAddr, bBuf, 1, bWriteType);
        break;
    case 2:
        bBuf[0] = (dwData & 0x000000000000FF00) >> 8;
        bBuf[1] = dwData & 0x00000000000000FF;
        bRes = WriteFrame(bID, wAddr, bBuf, 2, bWriteType);
        break;
    case 3:
        bBuf[0] = (dwData & 0x0000000000FF0000) >> 16;
        bBuf[1] = (dwData & 0x000000000000FF00) >> 8;
        bBuf[2] = dwData & 0x00000000000000FF;
        bRes = WriteFrame(bID, wAddr, bBuf, 3, bWriteType);
        break;
    case 4:
        bBuf[0] = (dwData & 0x00000000FF000000) >> 24;
        bBuf[1] = (dwData & 0x0000000000FF0000) >> 16;
        bBuf[2] = (dwData & 0x000000000000FF00) >> 8;
        bBuf[3] = dwData & 0x00000000000000FF;
        bRes = WriteFrame(bID, wAddr, bBuf, 4, bWriteType);
        break;
    case 5:
        bBuf[0] = (dwData & 0x000000FF00000000) >> 32;
        bBuf[1] = (dwData & 0x00000000FF000000) >> 24;
        bBuf[2] = (dwData & 0x0000000000FF0000) >> 16;
        bBuf[3] = (dwData & 0x000000000000FF00) >> 8;
        bBuf[4] = dwData & 0x00000000000000FF;
        bRes = WriteFrame(bID, wAddr, bBuf, 5, bWriteType);
        break;
    case 6:
        bBuf[0] = (dwData & 0x0000FF0000000000) >> 40;
        bBuf[1] = (dwData & 0x000000FF00000000) >> 32;
        bBuf[2] = (dwData & 0x00000000FF000000) >> 24;
        bBuf[3] = (dwData & 0x0000000000FF0000) >> 16;
        bBuf[4] = (dwData & 0x000000000000FF00) >> 8;
        bBuf[5] = dwData & 0x00000000000000FF;
        bRes = WriteFrame(bID, wAddr, bBuf, 6, bWriteType);
        break;
    case 7:
        bBuf[0] = (dwData & 0x00FF000000000000) >> 48;
        bBuf[1] = (dwData & 0x0000FF0000000000) >> 40;
        bBuf[2] = (dwData & 0x000000FF00000000) >> 32;
        bBuf[3] = (dwData & 0x00000000FF000000) >> 24;
        bBuf[4] = (dwData & 0x0000000000FF0000) >> 16;
        bBuf[5] = (dwData & 0x000000000000FF00) >> 8;
        bBuf[6] = dwData & 0x00000000000000FF;
        bRes = WriteFrame(bID, wAddr, bBuf, 7, bWriteType);
        break;
    case 8:
        bBuf[0] = (dwData & 0xFF00000000000000) >> 56;
        bBuf[1] = (dwData & 0x00FF000000000000) >> 48;
        bBuf[2] = (dwData & 0x0000FF0000000000) >> 40;
        bBuf[3] = (dwData & 0x000000FF00000000) >> 32;
        bBuf[4] = (dwData & 0x00000000FF000000) >> 24;
        bBuf[5] = (dwData & 0x0000000000FF0000) >> 16;
        bBuf[6] = (dwData & 0x000000000000FF00) >> 8;
        bBuf[7] = dwData & 0x00000000000000FF;
        bRes = WriteFrame(bID, wAddr, bBuf, 8, bWriteType);
        break;
    default:
        return -1;
    }

    return bRes;
}

/* 中文说明：在一个 nCS 低电平窗口内发送 0xFF 提供时钟并接收 BQ
 * 响应。返回实际收到的字节数；少收的情况由 ReadReg 的严格帧校验拦截。 */
uint32_t Receive_TO(
    SPI_Module* base, uint32_t length, uint8_t *data, uint32_t timeout)
{
    uint32_t i;
    uint8_t received;

    if (base == NULL || data == NULL || length == 0u) {
        return 0u;
    }
    if (timeout == 0u) {
        timeout = BQ_SPI_DEFAULT_TIMEOUT_COUNT;
    }

    // 首字节前拉低 nCS 并留出建立时间。
    BQ_GPIO_Write(MSP_WAKE_NPCS_PORT, MSP_WAKE_NPCS_PIN, 0);
    DEVICE_DELAY_US(10);

    for (i = 0u; i < length; i++) {
        if (!BQ_SPI_TxRx(base, 0xFFu, &received, timeout)) {
            break;
        }
        data[i] = received;
    }

    // 最后一个字节完成后再拉高 nCS。
    DEVICE_DELAY_US(10);
    BQ_GPIO_Write(MSP_WAKE_NPCS_PORT, MSP_WAKE_NPCS_PIN, 1);
    // 保证相邻 BQ 命令之间的最小空闲间隔。
    DEVICE_DELAY_US(10);
    
    return i;
}

/* 中文说明：寄存器读入口。先发送“地址+期望返回长度”的读请求，再接收
 * N+6 字节响应，最后校验长度、帧头、设备地址、寄存器地址和 CRC16。
 * 只有全部校验通过才把本次读取视为成功。 */
int ReadReg(uint8_t bID, uint16_t wAddr, uint8_t * pData, uint8_t bLen, uint32_t dwTimeOut,
        uint8_t bWriteType) {
        
    uint32_t Timeout_count;
    uint32_t response_length;
    int request_result;

    if (pData == NULL || bLen == 0u || bLen > 128u) {
        return -1;
    }
    if (((bWriteType != FRMWRT_SGL_R) &&
         (bWriteType != FRMWRT_ALL_R)) ||
        ((bWriteType == FRMWRT_SGL_R) && (bID >= TOTALBOARDS))) {
        return -1;
    }

    // 检查设备地址、寄存器地址、接收缓冲区、长度和读取类型。
    bRes = 0;
    Timeout_count = (dwTimeOut != 0u) ?
                    dwTimeOut : BQ_SPI_DEFAULT_TIMEOUT_COUNT;

    // 每个响应为长度(1)+设备标识(1)+地址(2)+数据(N)+CRC(2)，共 N+6 字节。
    // 每帧固定开销为 6 字节；广播读取的总长度再乘设备数量。
    if (bWriteType == FRMWRT_SGL_R) {
        response_length = (uint32_t)bLen + 6u;

    } else if (bWriteType == FRMWRT_ALL_R) {
        response_length = ((uint32_t)bLen + 6u) * TOTALBOARDS;
    } else {
        return -1;
    }

    if (response_length == 0u) {
        return -1;
    }

    // 请求帧和响应帧是两个独立的 nCS 窗口。
    request_result = ReadFrameReq(bID, wAddr, bLen, bWriteType);
    if (request_result <= 0) {
        return -1;
    }

    memset(pData, 0, response_length);
    bRes = (int)Receive_TO(
        mySPI0_BASE, response_length, pData, Timeout_count);
    if (BQ7982X_ValidateReadFrames(
            pData, bID, wAddr, bLen, bWriteType, bRes) != 0) {
        return -1;
    }
    return bRes;
}

/* 中文说明：验证 BQ 读响应。单帧格式为：长度(1)、设备标识(1)、
 * 寄存器地址(2)、数据(N)、CRC(2)。广播响应还要逐板核对设备顺序。 */
int BQ7982X_ValidateReadFrames(
    const uint8_t *pData, uint8_t bID, uint16_t wAddr, uint8_t bLen,
    uint8_t bReadType, int received)
{
    uint8_t frame;
    uint8_t frame_count;
    uint16_t frame_len;

    if (pData == NULL || bLen == 0u || bLen > 128u) {
        return -1;
    }

    if (bReadType == FRMWRT_SGL_R) {
        if (bID >= TOTALBOARDS) {
            return -1;
        }
        frame_count = 1u;
    } else if (bReadType == FRMWRT_ALL_R) {
        frame_count = TOTALBOARDS;
    } else {
        return -1;
    }

    frame_len = (uint16_t)bLen + 6u;
    if (received != (int)((uint16_t)frame_count * frame_len)) {
        return -1;
    }

    // 广播响应按设备地址从高到低排列；单播只校验指定设备。
    for (frame = 0u; frame < frame_count; frame++) {
        const uint8_t *frame_data =
            &pData[(uint16_t)frame * frame_len];
        uint8_t expected_id = (bReadType == FRMWRT_SGL_R) ?
            bID : (uint8_t)(TOTALBOARDS - 1u - frame);
        uint16_t crc;

        /* Bit 7 is not part of the 7-bit device address. Both 0x00 and
         * 0x80 have been observed for device 0 with valid frame CRCs. */
        if (frame_data[0] != (uint8_t)(bLen - 1u) ||
            (frame_data[1] & 0x7Fu) != expected_id ||
            frame_data[2] != (uint8_t)(wAddr >> 8) ||
            frame_data[3] != (uint8_t)wAddr) {
            return -1;
        }

        // CRC 覆盖响应头、地址和数据，不包含最后两个 CRC 字节。
        crc = CRC16((uint8_t *)frame_data, (int)bLen + 4);
        if (frame_data[bLen + 4u] != (uint8_t)(crc & 0xFFu) ||
            frame_data[bLen + 5u] != (uint8_t)(crc >> 8)) {
            return -1;
        }
    }

    return 0;
}

/* 中文说明：通用组帧和发送函数。帧由控制字、可选设备地址、寄存器
 * 地址、数据和 CRC16 构成，并在同一个 nCS 有效窗口内逐字节发送。 */
int WriteFrame(uint8_t bID, uint16_t wAddr, uint8_t * pData, uint8_t bLen, uint8_t bWriteType) {
    int bPktLen = 0;
    uint8_t * pBuf = pFrame;
    uint8_t received;

    if (pData == NULL || bLen == 0u || bLen > sizeof(bBuf)) {
        return -1;
    }
    if (((bWriteType != FRMWRT_SGL_R) &&
         (bWriteType != FRMWRT_SGL_W) &&
         (bWriteType != FRMWRT_ALL_R) &&
         (bWriteType != FRMWRT_ALL_W)) ||
        (((bWriteType == FRMWRT_SGL_R) ||
          (bWriteType == FRMWRT_SGL_W)) && (bID >= TOTALBOARDS))) {
        return -1;
    }

    memset(pFrame, 0x7F, sizeof(pFrame)); // 未使用区填固定值，便于调试观察。
    // 控制字：bit7 命令标志，bit6～4 帧类型，写帧低位为长度减 1。
    // 控制字低位只在普通写帧中携带“数据长度减 1”。
    *pBuf++ = 0x80 | (bWriteType) | ((bWriteType & 0x08) ? bLen - 0x01 : 0x00);
    
    // 单播帧携带目标设备 ID，广播帧不携带。
    if (bWriteType == FRMWRT_SGL_R || bWriteType == FRMWRT_SGL_W)
    {
        *pBuf++ = (bID & 0x00FF);
    }
    
    // 寄存器地址按高字节在前写入。
    *pBuf++ = (wAddr & 0xFF00) >> 8;
    *pBuf++ = wAddr & 0x00FF;

    // 追加数据区。
    while (bLen--)
        *pBuf++ = *pData++;

    bPktLen = pBuf - pFrame;

    // CRC 覆盖控制字到数据区，帧尾按低字节在前追加。
    wCRC = CRC16(pFrame, bPktLen);
    *pBuf++ = wCRC & 0x00FF;
    *pBuf++ = (wCRC & 0xFF00) >> 8;
    bPktLen += 2;

    // 在一个 nCS 窗口中发送完整 SPI 帧。
    // 首字节前拉低 nCS 并满足建立时间。
		BQ_GPIO_Write(MSP_WAKE_NPCS_PORT, MSP_WAKE_NPCS_PIN, 0);
    DEVICE_DELAY_US(10);

    uint8_t i;
    for (i = 0u; i < bPktLen; i++) {
        if (!BQ_SPI_TxRx(
                    mySPI0_BASE, pFrame[i], &received,
                    BQ_SPI_DEFAULT_TIMEOUT_COUNT)) {
            BQ_GPIO_Write(MSP_WAKE_NPCS_PORT, MSP_WAKE_NPCS_PIN, 1);
            DEVICE_DELAY_US(10);
            return -1;
        }
    }

    // 最后一个字节完成后再释放 nCS。
    DEVICE_DELAY_US(10);      
		BQ_GPIO_Write(MSP_WAKE_NPCS_PORT, MSP_WAKE_NPCS_PIN, 1);
    // 保证命令间隔。
    DEVICE_DELAY_US(10);
    return bPktLen;
}

/* 中文说明：BQ 读操作的请求阶段。协议要求发送“返回字节数减 1”；
 * 本函数只发请求，真实响应由 ReadReg 随后调用 Receive_TO 读取。 */
int ReadFrameReq(uint8_t bID, uint16_t wAddr, uint8_t bByteToReturn, uint8_t bWriteType) {
    bReturn = bByteToReturn - 1;

    if (bReturn > 127)
        return 0;

    // 读请求的数据区写入“期望返回长度减 1”。
    return WriteFrame(bID, wAddr, &bReturn, 1, bWriteType);
}

// CRC16 查表使用反射多项式 0xA001。
const uint16_t crc16_table[256] = { 0x0000, 0xC0C1, 0xC181, 0x0140, 0xC301,
        0x03C0, 0x0280, 0xC241, 0xC601, 0x06C0, 0x0780, 0xC741, 0x0500, 0xC5C1,
        0xC481, 0x0440, 0xCC01, 0x0CC0, 0x0D80, 0xCD41, 0x0F00, 0xCFC1, 0xCE81,
        0x0E40, 0x0A00, 0xCAC1, 0xCB81, 0x0B40, 0xC901, 0x09C0, 0x0880, 0xC841,
        0xD801, 0x18C0, 0x1980, 0xD941, 0x1B00, 0xDBC1, 0xDA81, 0x1A40, 0x1E00,
        0xDEC1, 0xDF81, 0x1F40, 0xDD01, 0x1DC0, 0x1C80, 0xDC41, 0x1400, 0xD4C1,
        0xD581, 0x1540, 0xD701, 0x17C0, 0x1680, 0xD641, 0xD201, 0x12C0, 0x1380,
        0xD341, 0x1100, 0xD1C1, 0xD081, 0x1040, 0xF001, 0x30C0, 0x3180, 0xF141,
        0x3300, 0xF3C1, 0xF281, 0x3240, 0x3600, 0xF6C1, 0xF781, 0x3740, 0xF501,
        0x35C0, 0x3480, 0xF441, 0x3C00, 0xFCC1, 0xFD81, 0x3D40, 0xFF01, 0x3FC0,
        0x3E80, 0xFE41, 0xFA01, 0x3AC0, 0x3B80, 0xFB41, 0x3900, 0xF9C1, 0xF881,
        0x3840, 0x2800, 0xE8C1, 0xE981, 0x2940, 0xEB01, 0x2BC0, 0x2A80, 0xEA41,
        0xEE01, 0x2EC0, 0x2F80, 0xEF41, 0x2D00, 0xEDC1, 0xEC81, 0x2C40, 0xE401,
        0x24C0, 0x2580, 0xE541, 0x2700, 0xE7C1, 0xE681, 0x2640, 0x2200, 0xE2C1,
        0xE381, 0x2340, 0xE101, 0x21C0, 0x2080, 0xE041, 0xA001, 0x60C0, 0x6180,
        0xA141, 0x6300, 0xA3C1, 0xA281, 0x6240, 0x6600, 0xA6C1, 0xA781, 0x6740,
        0xA501, 0x65C0, 0x6480, 0xA441, 0x6C00, 0xACC1, 0xAD81, 0x6D40, 0xAF01,
        0x6FC0, 0x6E80, 0xAE41, 0xAA01, 0x6AC0, 0x6B80, 0xAB41, 0x6900, 0xA9C1,
        0xA881, 0x6840, 0x7800, 0xB8C1, 0xB981, 0x7940, 0xBB01, 0x7BC0, 0x7A80,
        0xBA41, 0xBE01, 0x7EC0, 0x7F80, 0xBF41, 0x7D00, 0xBDC1, 0xBC81, 0x7C40,
        0xB401, 0x74C0, 0x7580, 0xB541, 0x7700, 0xB7C1, 0xB681, 0x7640, 0x7200,
        0xB2C1, 0xB381, 0x7340, 0xB101, 0x71C0, 0x7080, 0xB041, 0x5000, 0x90C1,
        0x9181, 0x5140, 0x9301, 0x53C0, 0x5280, 0x9241, 0x9601, 0x56C0, 0x5780,
        0x9741, 0x5500, 0x95C1, 0x9481, 0x5440, 0x9C01, 0x5CC0, 0x5D80, 0x9D41,
        0x5F00, 0x9FC1, 0x9E81, 0x5E40, 0x5A00, 0x9AC1, 0x9B81, 0x5B40, 0x9901,
        0x59C0, 0x5880, 0x9841, 0x8801, 0x48C0, 0x4980, 0x8941, 0x4B00, 0x8BC1,
        0x8A81, 0x4A40, 0x4E00, 0x8EC1, 0x8F81, 0x4F40, 0x8D01, 0x4DC0, 0x4C80,
        0x8C41, 0x4400, 0x84C1, 0x8581, 0x4540, 0x8701, 0x47C0, 0x4680, 0x8641,
        0x8201, 0x42C0, 0x4380, 0x8341, 0x4100, 0x81C1, 0x8081, 0x4040 };

/* 中文说明：计算 BQ 帧 CRC16。初值 0xFFFF，使用反射多项式 0xA001；
 * 结果在发送帧中按低字节、高字节顺序追加。 */
uint16_t CRC16(uint8_t *pBuf, int nLen) {
    uint16_t wCRC = 0xFFFF;
    int i;

    for (i = 0; i < nLen; i++) {
        wCRC ^= (*pBuf++) & 0x00FF;
        wCRC = crc16_table[wCRC & 0x00FF] ^ (wCRC >> 8);
    }

    return wCRC;
}
//****************************
// BQ 寄存器读写函数结束。
//****************************

//EOF
