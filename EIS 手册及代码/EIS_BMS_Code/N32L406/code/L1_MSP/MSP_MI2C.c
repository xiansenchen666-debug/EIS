/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            MSP_MI2C.c
 * @brief           I2C 主机轮询模式 — 阻塞读写, 内置总线复位/看门狗/错误计数
 * @details         设计原则:
 *                  - 纯轮询, 不依赖中断/RTOS
 *                  - 三级超时: START 2ms (无设备快速退出) / ADDR 5ms / DATA 200ms
 *                  - 连续 3 次通信失败自动硬件复位 I2C 外设
 *                  - 总线拉死时发送 9 个 SCL 脉冲解除从机死锁
 *                  - MSP_MI2C_Process 需定时调用(喂看门狗+复位检测)
 *                  - 8bit / 16bit 寄存器地址通过不同函数接口区分
 *
 *                  参考 SDK 例程: I2C_Master (N32G033 SDK 1.2.0)
 * @author          zhuyongjun@depower.com.cn
 * @version         V4.00
 * @date            2024-11-23
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
#include "ProjectConfig.h"
#include "MSP_INIT_LIST.h"
#include "MSP_GPIO.h"
#include "MSP_MI2C.h"

#define DBG_LEVEL DBG_WARNING
#define DBG_SECTION_NAME  "MI2C"
#include <rtdbg.h>

const uint8_t gMspMI2C_Ver = (4);

#ifdef MSP_USED_MODULE_MI2C

#define MI2C_MAX_ERR_CNT     3
#define MI2C_WDOG_RESET      MSP_MI2C_WATCHDOGCOUNT

/** 禁止在中断上下文调用 — Cortex-M IPSR 非零表示正在处理异常 */
#define MI2C_ISR_GUARD(bus)  do { if (__get_IPSR() != 0) { LOG_E("MI2C%d called from ISR!", bus); return MI2C_ERR_BUSY; } } while(0)

static struct {
    uint8_t  busy;
    uint32_t wdog;
    uint32_t err_cnt;
    uint32_t comm_cnt;
    uint32_t err_total;
} gMI2C[eMSP_MI2C_Max];

/* ==================================================================================================================
 * 超时/等待辅助
 * ================================================================================================================== */

/**
 * @brief  获取 I2C 硬件指针
 */
static I2C_Module* MI2C_GetHw(eMSP_MI2C_ENUM bus) { return cgMSPMI2CList[bus].I2Cx; }

/**
 * @brief  检查是否超时 (tick 回绕安全)
 * @param  deadline  截止时间 (sys_gettick() + timeout_ms)
 * @return 1=已超时, 0=未超时
 */
static int MI2C_Timeout(uint32_t deadline)
{
    return (int32_t)(sys_gettick() - deadline) >= 0;
}

/**
 * @brief  等待 I2C BUSY 标志清除
 * @param  timeout_ms  超时时间 (ms)
 * @return 0=成功, -1=超时
 */
static int MI2C_WaitBusy(eMSP_MI2C_ENUM bus, uint32_t timeout_ms)
{
    uint32_t dl = sys_gettick() + timeout_ms;
    while (I2C_GetFlag(MI2C_GetHw(bus), I2C_FLAG_BUSY))
        if (MI2C_Timeout(dl)) return -1;
    return 0;
}

/**
 * @brief  等待 I2C CheckEvent 通过
 * @param  event       SDK 事件宏 (如 I2C_EVT_MASTER_MODE_FLAG)
 * @param  timeout_ms  超时时间 (ms)
 * @return 0=成功, -1=超时
 */
static int MI2C_WaitEvent(eMSP_MI2C_ENUM bus, uint32_t event, uint32_t timeout_ms)
{
    uint32_t dl = sys_gettick() + timeout_ms;
    while (!I2C_CheckEvent(MI2C_GetHw(bus), event))
        if (MI2C_Timeout(dl)) return -1;
    return 0;
}

/**
 * @brief  等待 I2C 单个标志位置位
 * @param  flag        SDK 标志宏 (如 I2C_FLAG_RXDATNE)
 * @param  timeout_ms  超时时间 (ms)
 * @return 0=成功, -1=超时
 */
static int MI2C_WaitFlag(eMSP_MI2C_ENUM bus, uint32_t flag, uint32_t timeout_ms)
{
    uint32_t dl = sys_gettick() + timeout_ms;
    while (!I2C_GetFlag(MI2C_GetHw(bus), flag))
        if (MI2C_Timeout(dl)) return -1;
    return 0;
}

/* ==================================================================================================================
 * 错误清理 — 发送 STOP 并返回错误码
 * ================================================================================================================== */

/**
 * @brief  发送 STOP 并返回指定错误码
 * @note   错误退出统一入口, 避免 goto.
 */
static eMI2C_Result MI2C_ErrorStop(I2C_Module *i2c, eMI2C_Result err)
{
    I2C_GenerateStop(i2c, ENABLE);
    return err;
}

/**
 * @brief  发送 STOP 并返回 TIMEOUT
 */
static eMI2C_Result MI2C_ErrTimeout(I2C_Module *i2c)
{
    return MI2C_ErrorStop(i2c, MI2C_ERR_TIMEOUT);
}

/**
 * @brief  发送 STOP 并返回 NACK
 */
static eMI2C_Result MI2C_ErrNack(I2C_Module *i2c)
{
    return MI2C_ErrorStop(i2c, MI2C_ERR_NACK);
}

/* ==================================================================================================================
 * 总线复位 — 发送 9 个 SCL 脉冲解除从机死锁
 * ================================================================================================================== */

/**
 * @brief  总线复位: GPIO 模拟 9 个 SCL 脉冲解除从机死锁, 然后恢复 I2C AF 模式
 */
static void MI2C_BusReset(eMSP_MI2C_ENUM bus)
{
    const tMSP_MI2C_LIST *p = &cgMSPMI2CList[bus];
    GPIO_Module* scl_gpio = MSP_GPIO_GetPortBase(p->SclPort);
    GPIO_Module* sda_gpio = MSP_GPIO_GetPortBase(p->SdaPort);
    uint16_t scl_pin = MSP_GPIO_PinMaskFromNum(p->SclPin);
    uint16_t sda_pin = MSP_GPIO_PinMaskFromNum(p->SdaPin);

    I2C_Enable(p->I2Cx, DISABLE);
    I2C_DeInit(p->I2Cx);

    MSP_GPIO_Init_Pin(scl_gpio, scl_pin, GPIO_MODE_OUTPUT_PP, GPIO_NO_PULL, GPIO_NO_AF);
    delayus(200);

    for (uint8_t i = 0; i < 9; i++)
    {
        GPIO_WriteBit(scl_gpio, scl_pin, Bit_RESET);  delayus(10);
        GPIO_WriteBit(scl_gpio, scl_pin, Bit_SET);    delayus(10);
    }

    MSP_GPIO_Init_Pin(scl_gpio, scl_pin, GPIO_MODE_AF_OD, GPIO_PULL_UP, p->SclAf);
    MSP_GPIO_Init_Pin(sda_gpio, sda_pin, GPIO_MODE_AF_OD, GPIO_PULL_UP, p->SdaAf);
}

/* ==================================================================================================================
 * 硬件初始化
 * ================================================================================================================== */

/**
 * @brief  I2C 硬件初始化: RCC + GPIO(AF_OD 上拉) + I2C 配置 + 使能
 */
static void MI2C_HwInit(eMSP_MI2C_ENUM bus)
{
    const tMSP_MI2C_LIST *p = &cgMSPMI2CList[bus];
    GPIO_Module* scl_gpio = MSP_GPIO_GetPortBase(p->SclPort);
    GPIO_Module* sda_gpio = MSP_GPIO_GetPortBase(p->SdaPort);
    uint16_t scl_pin = MSP_GPIO_PinMaskFromNum(p->SclPin);
    uint16_t sda_pin = MSP_GPIO_PinMaskFromNum(p->SdaPin);

    if (p->I2Cx == I2C1)
    {
        RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_I2C1, ENABLE);
    }
    else
    {
        RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_I2C2, ENABLE);
    }

    scl_gpio->POD |= scl_pin;
    sda_gpio->POD |= sda_pin;

    I2C_DeInit(p->I2Cx);

    MSP_GPIO_Init_Pin(scl_gpio, scl_pin, GPIO_MODE_AF_OD, GPIO_PULL_UP, p->SclAf);
    MSP_GPIO_Init_Pin(sda_gpio, sda_pin, GPIO_MODE_AF_OD, GPIO_PULL_UP, p->SdaAf);

    I2C_InitType cfg;
    I2C_InitStruct(&cfg);
    cfg.BusMode     = I2C_BUSMODE_I2C;
    cfg.FmDutyCycle = I2C_FMDUTYCYCLE_2;
    cfg.OwnAddr1    = 0;
    cfg.AckEnable   = I2C_ACKEN;
    cfg.AddrMode    = I2C_ADDR_MODE_7BIT;
    cfg.ClkSpeed    = p->BaudRate;
    I2C_Init(p->I2Cx, &cfg);
#ifdef I2C_TIMEOUT_LOW
    I2C_EnableTimeoutDetect(p->I2Cx, I2C_TIMEOUT_LOW, DISABLE);
#endif
    I2C_Enable(p->I2Cx, ENABLE);
}

/* ==================================================================================================================
 * 写操作核心 — 寄存器地址宽度参数化
 *
 * START → DEVADDR(W) → REG(1/2B) → DATA... → STOP
 *  EV5      EV6             TXDE       EV8        EV8-2
 * ================================================================================================================== */

/**
 * @brief  I2C 写操作核心
 * @param  reg_bytes  寄存器地址字节数 (1=8bit, 2=16bit)
 * @note   三级超时: EV5=START, EV6=ADDR, 其余=DATA
 */
static eMI2C_Result MI2C_WriteCore(eMSP_MI2C_ENUM bus, uint8_t dev, uint16_t reg,
                                    const uint8_t *data, uint8_t len, uint8_t reg_bytes)
{
    I2C_Module *i2c = MI2C_GetHw(bus);

    if (MI2C_WaitBusy(bus, 1)) return MI2C_ERR_BUSY;

    /* START → EV5 */
    I2C_GenerateStart(i2c, ENABLE);
    if (MI2C_WaitEvent(bus, I2C_EVT_MASTER_MODE_FLAG, MSP_MI2C_TO_START))
        return MI2C_ErrTimeout(i2c);

    /* DEVADDR(W) → EV6 */
    I2C_SendAddr7bit(i2c, dev << 1, I2C_DIRECTION_SEND);
    if (MI2C_WaitEvent(bus, I2C_EVT_MASTER_TXMODE_FLAG, MSP_MI2C_TO_ADDR))
        return I2C_GetFlag(i2c, I2C_FLAG_ACKFAIL) ? MI2C_ErrNack(i2c) : MI2C_ErrTimeout(i2c);

    /* Register address → EV8 */
    if (reg_bytes == 2)
    {
        I2C_SendData(i2c, (uint8_t)(reg >> 8));
        if (MI2C_WaitEvent(bus, I2C_EVT_MASTER_DATA_SENDING, MSP_MI2C_TO_ADDR))
            return MI2C_ErrTimeout(i2c);
    }
    I2C_SendData(i2c, (uint8_t)(reg));
    if (MI2C_WaitEvent(bus, I2C_EVT_MASTER_DATA_SENDING, MSP_MI2C_TO_ADDR))
        return MI2C_ErrTimeout(i2c);

    /* Data phase → EV8 loop → EV8-2 */
    for (uint8_t i = 0; i < len; i++)
    {
        I2C_SendData(i2c, data[i]);
        if (MI2C_WaitEvent(bus, I2C_EVT_MASTER_DATA_SENDING, MSP_MI2C_TO_DATA))
            return MI2C_ErrTimeout(i2c);
    }

    if (MI2C_WaitEvent(bus, I2C_EVT_MASTER_DATA_SENDED, MSP_MI2C_TO_DATA))
        return MI2C_ErrTimeout(i2c);

    I2C_GenerateStop(i2c, ENABLE);
    MI2C_WaitBusy(bus, MSP_MI2C_TO_DATA);
    return MI2C_OK;
}

/* ==================================================================================================================
 * 读操作核心 — 寄存器地址宽度参数化
 *
 * START → DEVADDR(W) → REG → RESTART → DEVADDR(R) → DATA... → STOP
 *  EV5     EV6           TXDE    EV5       EV6(RX)
 * ================================================================================================================== */

/**
 * @brief  I2C 读操作核心
 * @param  reg_bytes  寄存器地址字节数 (1=8bit, 2=16bit)
 * @note   参考 SDK I2C_Master/i2c_master_recv(), len=1/2/≥3 分别处理
 */
static eMI2C_Result MI2C_ReadCore(eMSP_MI2C_ENUM bus, uint8_t dev, uint16_t reg,
                                   uint8_t *data, uint8_t len, uint8_t reg_bytes)
{
    I2C_Module *i2c = MI2C_GetHw(bus);

    if (MI2C_WaitBusy(bus, 1)) return MI2C_ERR_BUSY;

    /* ---- Phase 1: write register address ---- */
    I2C_GenerateStart(i2c, ENABLE);
    if (MI2C_WaitEvent(bus, I2C_EVT_MASTER_MODE_FLAG, MSP_MI2C_TO_START))
        return MI2C_ErrTimeout(i2c);

    I2C_SendAddr7bit(i2c, dev << 1, I2C_DIRECTION_SEND);
    if (MI2C_WaitEvent(bus, I2C_EVT_MASTER_TXMODE_FLAG, MSP_MI2C_TO_ADDR))
        return I2C_GetFlag(i2c, I2C_FLAG_ACKFAIL) ? MI2C_ErrNack(i2c) : MI2C_ErrTimeout(i2c);

    if (reg_bytes == 2)
    {
        I2C_SendData(i2c, (uint8_t)(reg >> 8));
        if (MI2C_WaitEvent(bus, I2C_EVT_MASTER_DATA_SENDING, MSP_MI2C_TO_ADDR))
            return MI2C_ErrTimeout(i2c);
    }
    I2C_SendData(i2c, (uint8_t)(reg));
    if (MI2C_WaitEvent(bus, I2C_EVT_MASTER_DATA_SENDING, MSP_MI2C_TO_ADDR))
        return MI2C_ErrTimeout(i2c);

    /* ---- Phase 2: RESTART + read ---- */
    I2C_GenerateStart(i2c, ENABLE);
    if (MI2C_WaitEvent(bus, I2C_EVT_MASTER_MODE_FLAG, MSP_MI2C_TO_START))
        return MI2C_ErrTimeout(i2c);

    I2C_SendAddr7bit(i2c, dev << 1, I2C_DIRECTION_RECV);
    if (MI2C_WaitEvent(bus, I2C_EVT_MASTER_RXMODE_FLAG, MSP_MI2C_TO_ADDR))
        return I2C_GetFlag(i2c, I2C_FLAG_ACKFAIL) ? MI2C_ErrNack(i2c) : MI2C_ErrTimeout(i2c);

    /* ---- Data receive (分 len=1 / 2 / ≥3) ---- */
    if (len == 1)
    {
        I2C_ConfigAck(i2c, DISABLE);
        (void)(i2c->STS1); (void)(i2c->STS2);
        I2C_GenerateStop(i2c, ENABLE);
        if (MI2C_WaitFlag(bus, I2C_FLAG_RXDATNE, MSP_MI2C_TO_DATA))
            return MI2C_ErrorStop(i2c, MI2C_ERR_TIMEOUT);
        data[0] = I2C_RecvData(i2c);
    }
    else if (len == 2)
    {
        I2C_ConfigNackLocation(i2c, I2C_NACK_POS_NEXT);
        (void)(i2c->STS1); (void)(i2c->STS2);
        I2C_ConfigAck(i2c, DISABLE);
        if (MI2C_WaitFlag(bus, I2C_FLAG_BYTEF, MSP_MI2C_TO_DATA))
            return MI2C_ErrorStop(i2c, MI2C_ERR_TIMEOUT);
        I2C_GenerateStop(i2c, ENABLE);
        data[0] = I2C_RecvData(i2c);
        data[1] = I2C_RecvData(i2c);
        I2C_ConfigNackLocation(i2c, I2C_NACK_POS_CURRENT);
    }
    else /* len >= 3 */
    {
        I2C_ConfigAck(i2c, ENABLE);
        (void)(i2c->STS1); (void)(i2c->STS2);
        for (uint8_t i = 0; i < len - 3; i++)
        {
            if (MI2C_WaitFlag(bus, I2C_FLAG_RXDATNE, MSP_MI2C_TO_DATA))
                return MI2C_ErrorStop(i2c, MI2C_ERR_TIMEOUT);
            data[i] = I2C_RecvData(i2c);
        }
        /* 最后 3 字节复用 len=2 逻辑 */
        if (MI2C_WaitFlag(bus, I2C_FLAG_BYTEF, MSP_MI2C_TO_DATA))
            return MI2C_ErrorStop(i2c, MI2C_ERR_TIMEOUT);
        I2C_ConfigAck(i2c, DISABLE);
        data[len - 3] = I2C_RecvData(i2c);
        if (MI2C_WaitFlag(bus, I2C_FLAG_BYTEF, MSP_MI2C_TO_DATA))
            return MI2C_ErrorStop(i2c, MI2C_ERR_TIMEOUT);
        I2C_GenerateStop(i2c, ENABLE);
        data[len - 2] = I2C_RecvData(i2c);
        data[len - 1] = I2C_RecvData(i2c);
    }

    MI2C_WaitBusy(bus, MSP_MI2C_TO_DATA);
    return MI2C_OK;
}

/* ==================================================================================================================
 * 带重试的对外接口
 * ================================================================================================================== */

/**
 * @brief  读写重试调度 (共用)
 */
static eMI2C_Result MI2C_DoWithRetry(eMSP_MI2C_ENUM bus, uint8_t dev, uint16_t reg,
                                      const uint8_t *wdata, uint8_t *rdata,
                                      uint8_t len, uint8_t reg_bytes, int is_read)
{
    for (int retry = 0; retry < MI2C_MAX_ERR_CNT; retry++)
    {
        if (gMI2C[bus].wdog == 0) return MI2C_ERR_RESET;
        gMI2C[bus].busy = 1;

        eMI2C_Result r = is_read
            ? MI2C_ReadCore(bus, dev, reg, rdata, len, reg_bytes)
            : MI2C_WriteCore(bus, dev, reg, wdata, len, reg_bytes);

        if (r == MI2C_OK) { gMI2C[bus].busy = 0; return MI2C_OK; }
    }

    gMI2C[bus].busy = 0;
    gMI2C[bus].err_cnt++;
    gMI2C[bus].err_total++;
    return MI2C_ERR_TIMEOUT;
}

/* ---- 8bit 寄存器地址 ---- */

/**
 * @brief  I2C 写 (8bit 寄存器地址)
 * @note   内部 3 次重试, 失败累计 err_cnt
 */
eMI2C_Result MSP_MI2C_Write(eMSP_MI2C_ENUM bus, uint8_t dev, uint8_t reg, const uint8_t *data, uint8_t len)
{
    MI2C_ISR_GUARD(bus);
    gMI2C[bus].comm_cnt++;
    eMI2C_Result r = MI2C_DoWithRetry(bus, dev, reg, data, NULL, len, 1, 0);
    if (r != MI2C_OK)
        LOG_W("MI2C%d Write err: dev=0x%02X reg=0x%02X r=%d (cnt=%d err=%d)",
              bus, dev, reg, r, (int)gMI2C[bus].comm_cnt, (int)gMI2C[bus].err_total);
    else
        gMI2C[bus].err_cnt = 0;
    return r;
}

/**
 * @brief  I2C 读 (8bit 寄存器地址)
 */
eMI2C_Result MSP_MI2C_Read(eMSP_MI2C_ENUM bus, uint8_t dev, uint8_t reg, uint8_t *data, uint8_t len)
{
    MI2C_ISR_GUARD(bus);
    gMI2C[bus].comm_cnt++;
    eMI2C_Result r = MI2C_DoWithRetry(bus, dev, reg, NULL, data, len, 1, 1);
    if (r != MI2C_OK)
        LOG_W("MI2C%d Read err: dev=0x%02X reg=0x%02X r=%d (cnt=%d err=%d)",
              bus, dev, reg, r, (int)gMI2C[bus].comm_cnt, (int)gMI2C[bus].err_total);
    else
        gMI2C[bus].err_cnt = 0;
    return r;
}

/* ---- 16bit 寄存器地址 ---- */

/**
 * @brief  I2C 写 (16bit 寄存器地址)
 */
eMI2C_Result MSP_MI2C_Write16(eMSP_MI2C_ENUM bus, uint8_t dev, uint16_t reg, const uint8_t *data, uint8_t len)
{
    MI2C_ISR_GUARD(bus);
    gMI2C[bus].comm_cnt++;
    eMI2C_Result r = MI2C_DoWithRetry(bus, dev, reg, data, NULL, len, 2, 0);
    if (r != MI2C_OK)
        LOG_W("MI2C%d Write16 err: dev=0x%02X reg=0x%04X r=%d (cnt=%d err=%d)",
              bus, dev, reg, r, (int)gMI2C[bus].comm_cnt, (int)gMI2C[bus].err_total);
    else
        gMI2C[bus].err_cnt = 0;
    return r;
}

/**
 * @brief  I2C 读 (16bit 寄存器地址)
 */
eMI2C_Result MSP_MI2C_Read16(eMSP_MI2C_ENUM bus, uint8_t dev, uint16_t reg, uint8_t *data, uint8_t len)
{
    MI2C_ISR_GUARD(bus);
    gMI2C[bus].comm_cnt++;
    eMI2C_Result r = MI2C_DoWithRetry(bus, dev, reg, NULL, data, len, 2, 1);
    if (r != MI2C_OK)
        LOG_W("MI2C%d Read16 err: dev=0x%02X reg=0x%04X r=%d (cnt=%d err=%d)",
              bus, dev, reg, r, (int)gMI2C[bus].comm_cnt, (int)gMI2C[bus].err_total);
    else
        gMI2C[bus].err_cnt = 0;
    return r;
}

/* ==================================================================================================================
 * Init / DeInit / Service
 * ================================================================================================================== */

/**
 * @brief  初始化 I2C 主机
 * @note   先总线复位(9个SCL脉冲)再硬件初始化, 防死锁.
 */
void MSP_MI2C_Init(eMSP_MI2C_ENUM bus)
{
    MI2C_BusReset(bus);
    MI2C_HwInit(bus);
    gMI2C[bus].busy    = 0;
    gMI2C[bus].wdog    = MI2C_WDOG_RESET;
    gMI2C[bus].err_cnt = 0;
    LOG_I("MI2C%d init OK, baud=%d", bus, (int)cgMSPMI2CList[bus].BaudRate);
}

/**
 * @brief  反初始化 I2C 主机
 * @note   I2C 去初始化, GPIO 置模拟模式.
 */
void MSP_MI2C_DeInit(eMSP_MI2C_ENUM bus)
{
    const tMSP_MI2C_LIST *p = &cgMSPMI2CList[bus];
    GPIO_Module* scl_gpio = MSP_GPIO_GetPortBase(p->SclPort);
    GPIO_Module* sda_gpio = MSP_GPIO_GetPortBase(p->SdaPort);
    uint16_t scl_pin = MSP_GPIO_PinMaskFromNum(p->SclPin);
    uint16_t sda_pin = MSP_GPIO_PinMaskFromNum(p->SdaPin);
    I2C_DeInit(p->I2Cx);
    MSP_GPIO_Init_Pin(scl_gpio, scl_pin, GPIO_MODE_ANALOG, GPIO_NO_PULL, GPIO_NO_AF);
    MSP_GPIO_Init_Pin(sda_gpio, sda_pin, GPIO_MODE_ANALOG, GPIO_NO_PULL, GPIO_NO_AF);
    gMI2C[bus].busy = 0;
}

/**
 * @brief  I2C 主机定时处理 — 遍历所有通道
 * @note   自动遍历所有已配置通道: 不忙时喂狗; 连续 MI2C_MAX_ERR_CNT 次失败触发 DeInit+Init.
 */
void MSP_MI2C_Process(void)
{
    for (uint8_t bus = 0; bus < eMSP_MI2C_Max; bus++)
    {
        if (!gMI2C[bus].busy) gMI2C[bus].wdog = MI2C_WDOG_RESET;

        if (gMI2C[bus].err_cnt >= MI2C_MAX_ERR_CNT)
        {
            LOG_E("MI2C%d reset: %d consecutive errors", bus, (int)gMI2C[bus].err_cnt);
            MSP_MI2C_DeInit(bus);
            MSP_MI2C_Init(bus);
        }
    }
}

#endif
