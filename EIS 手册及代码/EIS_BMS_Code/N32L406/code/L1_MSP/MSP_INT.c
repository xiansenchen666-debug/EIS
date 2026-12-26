/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            MSP_INT.c
 * @brief           N32L406 external interrupt module.
 * @details         N32L406 EXTI uses one line per GPIO pin number. PortSource and PinSource are derived from
 *                  the MSP resource table, and shared IRQ vectors are dispatched by MSP_IT.c.
 *                  配置表只需填 Port+Pin+Mode+Pull + EDGE + PRIO + Hook,
 *                  其余参数(PORTSOURCE/PINSOURCE/LINE) 由 Init 内部分配.
 * @author          zhuyongjun@depower.com.cn
 * @version         V3.00
 * @date            2024-11-23
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#include "ProjectConfig.h"
#include "MSP_INIT_LIST.h"
#include "fsmkernel.h"

const uint8_t gMspINT_Ver = (3);

#ifdef MSP_USED_MODULE_INT
    
static uint8_t gsLineMark[16] =
{
    0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF,
};

/*******************************************************************************************************************
 * @brief      Convert ASCII GPIO port into N32L406 PortSource.
 *******************************************************************************************************************/
static uint8_t INT_GetPortSource(char port)
{
    if (port == 'A') return GPIOA_PORT_SOURCE;
    if (port == 'B') return GPIOB_PORT_SOURCE;
    if (port == 'C') return GPIOC_PORT_SOURCE;
    if (port == 'D') return GPIOD_PORT_SOURCE;
    return 0;
}

/*******************************************************************************************************************
 * @brief      Derive EXTI line data from Port+Pin.
 * @param      pPortSrc: [out] 返回 PortSource
 * @param      pPinSrc:  [out] 返回 PinSource (GPIO_PIN_SOURCE0~15)
 * @param      pLine:    [out] 返回 EXTI_LINE0~6 宏
 * @return     EXTI line index (0~15), >15 means invalid.
 *******************************************************************************************************************/
static uint8_t INT_GetEXTILine(char port, uint8_t pin, uint8_t *pPortSrc, uint8_t *pPinSrc, uint32_t *pLine)
{
    *pPortSrc = INT_GetPortSource(port);
    *pPinSrc  = pin;
    *pLine    = (uint32_t)(1u << pin);
    return pin;
}

/**
 * @brief   Get N32L406 IRQn for one EXTI line.
 * @param   line_idx EXTI line index.
 * @return  IRQn for the line group.
 */
static IRQn_Type INT_GetIRQn(uint8_t line_idx)
{
    if (line_idx == 0U) return EXTI0_IRQn;
    if (line_idx == 1U) return EXTI1_IRQn;
    if (line_idx == 2U) return EXTI2_IRQn;
    if (line_idx == 3U) return EXTI3_IRQn;
    if (line_idx == 4U) return EXTI4_IRQn;
    if (line_idx <= 9U) return EXTI9_5_IRQn;
    return EXTI15_10_IRQn;
}

/*******************************************************************************************************************
 * @brief      MSP_INT_ConnectCheck
 *******************************************************************************************************************/
bool MSP_INT_ConnectCheck(eMSP_INT_ENUM UserINT)
{
    if ((uint8_t)UserINT >= eMSP_INT_MAX) return false;

    if (GPIO_ReadInputDataBit(MSP_GPIO_GetPortBase(cgMSPINTList[UserINT].Port),
                              MSP_GPIO_PinMaskFromNum(cgMSPINTList[UserINT].Pin)) != cgMSPINTList[UserINT].CONNECT_LEVEL)
    {
        return false;
    }
    return true;
}

/*******************************************************************************************************************
 * @brief      MSP_INT_IRQHANDLER
 *******************************************************************************************************************/
void MSP_INT_IRQHANDLER(uint8_t LINE)
{
	if(LINE >= 16 || gsLineMark[LINE] >= eMSP_INT_MAX) return;

    if (RESET != EXTI_GetStatusFlag(EXTI_LINE0<<LINE))
    {
        EXTI_ClrITPendBit(EXTI_LINE0<<LINE);
        if(cgMSPINTList[gsLineMark[LINE]].COMM_FILTER_ENABLE)
        {
            delayus(10);
            if(!MSP_INT_ConnectCheck(gsLineMark[LINE])) return;
        }
        if(cgMSPINTList[gsLineMark[LINE]].INTHook != NULL)
        {
            cgMSPINTList[gsLineMark[LINE]].INTHook();
        }
        if(cgMSPINTList[gsLineMark[LINE]].TRIG_EVENT != Event_None)
        {
            fsmTrigerEvent(cgMSPINTList[gsLineMark[LINE]].TRIG_EVENT);
        }
    }
}

bool MSP_INT_Read(eMSP_INT_ENUM UserInt)
{
    for (uint8_t i = 0; i < 5; i++)
    {
        if (MSP_INT_ConnectCheck(UserInt) == false) return false;
        delayus(100);
    }
    return true;
}

bool MSP_INT_Read_WaitRelease(eMSP_INT_ENUM UserInt, uint16_t wait_ms)
{
    uint32_t start_tick;

    if (MSP_INT_Read(UserInt) == false) return false;

    start_tick = gTickMs;

    while (MSP_INT_ConnectCheck(UserInt) == true)
    {
        if ((gTickMs - start_tick) >= wait_ms) return false;
        delayus(100);
    }
    return true;
}

/*******************************************************************************************************************
 * @brief      MSP_INT_Init
 * @attention  从 GPIOx+PIN 自动推导 EXTI 线配置, 用户无需关心 PORTSOURCE/PINSOURCE/LINE.
 * @author     zhuyongjun
 *******************************************************************************************************************/
void MSP_INT_Init(eMSP_INT_ENUM UserInt)
{
    uint8_t  port_src, pin_src, line_idx;
    uint32_t line;

    if ((uint8_t)UserInt >= eMSP_INT_MAX) return;

    line_idx = INT_GetEXTILine(cgMSPINTList[UserInt].Port, cgMSPINTList[UserInt].Pin,
                               &port_src, &pin_src, &line);
    if (line_idx > 15) return;

    EXTI_InitType EXTI_InitStructure;
    NVIC_InitType NVIC_InitStruct;

    MSP_GPIO_Init_Pin(MSP_GPIO_GetPortBase(cgMSPINTList[UserInt].Port), MSP_GPIO_PinMaskFromNum(cgMSPINTList[UserInt].Pin),
                      cgMSPINTList[UserInt].Mode, cgMSPINTList[UserInt].Pull, GPIO_NO_AF);
    GPIO_ConfigEXTILine(port_src, pin_src);

    /* Publish the dispatch mapping and clear stale state before the EXTI line
     * can interrupt. The IRQ may already be enabled by another shared line. */
    gsLineMark[line_idx] = UserInt;
    EXTI_ClrITPendBit(line);

    EXTI_InitStructure.EXTI_Trigger = cgMSPINTList[UserInt].EDGE;
    EXTI_InitStructure.EXTI_Line    = line;
    EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_InitPeripheral(&EXTI_InitStructure);

    NVIC_InitStruct.NVIC_IRQChannelCmd      = ENABLE;
    NVIC_InitStruct.NVIC_IRQChannel         = INT_GetIRQn(line_idx);
    NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = cgMSPINTList[UserInt].PRIO;
    NVIC_InitStruct.NVIC_IRQChannelSubPriority = 0U;
    NVIC_Init(&NVIC_InitStruct);
}

/*******************************************************************************************************************
 * @brief      MSP_INT_DeInit
 *******************************************************************************************************************/
void MSP_INT_DeInit(eMSP_INT_ENUM UserInt)
{
    uint8_t  port_src, pin_src, line_idx;
    uint8_t  i;
    uint32_t line;
    IRQn_Type irqn;
    bool irq_in_use = false;

    if ((uint8_t)UserInt >= eMSP_INT_MAX) return;

    line_idx = INT_GetEXTILine(cgMSPINTList[UserInt].Port, cgMSPINTList[UserInt].Pin,
                               &port_src, &pin_src, &line);
    if (line_idx > 15) return;

    EXTI_InitType EXTI_InitStructure;
    
    EXTI_InitStructure.EXTI_Trigger = cgMSPINTList[UserInt].EDGE;
    EXTI_InitStructure.EXTI_Line    = line;
    EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_LineCmd = DISABLE;
    EXTI_InitPeripheral(&EXTI_InitStructure);
    EXTI_ClrITPendBit(line);
    gsLineMark[line_idx] = 0xFF;

    /* Shared EXTI vectors must remain enabled while another mapped line uses
     * the same IRQ channel. */
    irqn = INT_GetIRQn(line_idx);
    for (i = 0u; i < 16u; i++)
    {
        if ((gsLineMark[i] < eMSP_INT_MAX) && (INT_GetIRQn(i) == irqn))
        {
            irq_in_use = true;
            break;
        }
    }
    if (!irq_in_use)
    {
        NVIC_DisableIRQ(irqn);
    }

    MSP_GPIO_Init_Pin(MSP_GPIO_GetPortBase(cgMSPINTList[UserInt].Port), MSP_GPIO_PinMaskFromNum(cgMSPINTList[UserInt].Pin),
                      GPIO_MODE_ANALOG, GPIO_NO_PULL, GPIO_NO_AF);
}

#endif
