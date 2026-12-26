/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            MSP_COMP.c
 * @brief           None.
 * @details         None.
 * @attention       中断提取CAN数据到rx ringbuf中,调用发送接口函数会往tx ringbuf写入数据,需要调用timerun发送数据.
 * @author          zhuyongjun@depower.com.cn
 * @version         V2.00
 * @date            2025-01-14
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
#include "MSP_INIT_LIST.h"

#include "MSP_COMP.h"

__attribute__((weak)) void MSP_COMP_IRQ_Hook(void) {}

#ifdef MSP_USED_MODULE_COMP
    
void COMP_1_2_IRQHandler(void)
{
    if ((COMP_GetIntStsOneComp(COMP1) == SET) || (EXTI_GetITStatus(EXTI_LINE21) != RESET))
    {
        EXTI_ClrITPendBit(EXTI_LINE21);
        MSP_COMP_IRQ_Hook();
    }
}

static void MSP_COMP_RCC_Init(void)
{
    RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_COMP | RCC_APB1_PERIPH_COMP_FILT, ENABLE);
    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOA | RCC_APB2_PERIPH_GPIOB, ENABLE);
}

static void MSP_COMP_GPIO_Init(void)
{
    /** @brief Initialize COMP GPIO PA0 as analog input. */
    MSP_GPIO_Init_Pin(GPIOA, GPIO_PIN_0, GPIO_MODE_ANALOG, GPIO_NO_PULL, GPIO_NO_AF);
}

static void MSP_COMP_Mode_Init(FunctionalState Cmd)
{
    COMP_InitType COMP_Initial;
    /*Initial comp*/
    COMP_StructInit(&COMP_Initial);
    COMP_Initial.InpSel     = COMP1_CTRL_INPSEL_PA0;
    COMP_Initial.InmSel     = COMP1_CTRL_INMSEL_VREF_VC1;
    COMP_Initial.SampWindow = 30U;
    COMP_Initial.Thresh     = 16U;
    COMP_Initial.FilterEn   = true;
    COMP_Initial.En         = (Cmd == ENABLE);
    COMP_SetRefScl(0U, false, 12U, (Cmd == ENABLE));
    COMP_Init(COMP1, &COMP_Initial);
    COMP_SetIntEn((Cmd == ENABLE) ? COMP_INTEN_CMP1IEN : 0U);
    COMP_Enable(COMP1, Cmd);
}

static void MSP_COMP_NVIC_Init(FunctionalState Cmd)
{
    EXTI_InitType EXTI_InitStructure;
    NVIC_InitType NVIC_InitStructure;
    
    EXTI_ClrITPendBit(EXTI_LINE21);
    EXTI_InitStructure.EXTI_Line = EXTI_LINE21;
    EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;
    EXTI_InitStructure.EXTI_LineCmd = Cmd;
    EXTI_InitPeripheral(&EXTI_InitStructure);

    NVIC_InitStructure.NVIC_IRQChannel                   = COMP_1_2_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0U;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = Cmd;
    NVIC_Init(&NVIC_InitStructure);
}

void MSP_COMP_Init(void)
{
    MSP_COMP_RCC_Init();
    MSP_COMP_GPIO_Init();
    MSP_COMP_Mode_Init(ENABLE);
    MSP_COMP_NVIC_Init(ENABLE);
}

void MSP_COMP_DeInit(void)
{
    MSP_COMP_RCC_Init();
    MSP_COMP_GPIO_Init();
    MSP_COMP_Mode_Init(DISABLE);
    MSP_COMP_NVIC_Init(DISABLE);
}

#endif
