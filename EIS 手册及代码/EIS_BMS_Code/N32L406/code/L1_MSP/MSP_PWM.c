/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            MSP_PWM.c
 * @brief           PWM module for N32L406 timer output.
 * @details         N32L406 timer resources are taken from cgMSPPWMList.
 *                    TIM4 — 系统定时器 (1ms中断+MONITOR计数), 禁止用于PWM
 *                    TIM6 — 低功耗休眠唤醒, 禁止用于PWM
 *
 *                  防呆: Init中校验TIMx只能为TIM1或TIM3, 否则断言报错
 *                  用户定义表直接填SDK宏(TIM1/TIM3, GPIO_AF3等), 其余由内部自动推导
 *
 *                  参考官方PWM_Output例程, 初始化流程:
 *                    RCC→GPIO(AF_PP)→时基→OC通道(PWM1)→OC预装载→AR预装载→PWM输出使能(TIM1)→启动定时器
 * @attention       版本5: struct改用TIM_Module*(用户写TIM1/TIM3), RCC从指针推导, 删掉TIM编号中间层
 * @author          zhuyongjun@depower.com.cn
 * @version         V5.00
 * @date            2025-05-09
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#include "MSP_INIT_LIST.h"
#include "MSP_GPIO.h"

const uint8_t gMspPWM_Ver = (5);

#ifdef MSP_USED_MODULE_PWM
static uint16_t gsPWMDuty[eMSP_PWM_Max] = {0};
static uint32_t gsPWMFreq[eMSP_PWM_Max] = {0};

/* ==================================================================================================================
 * 内部辅助函数 — 从TIMx指针推导SDK硬件参数
 * ================================================================================================================== */

/** TIMx → RCC外设宏 */
static void PWM_EnableTIMClock(TIM_Module* TIMx)
{
    if (TIMx == TIM1)
    {
        RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_TIM1, ENABLE);
    }
    else if (TIMx == TIM2)
    {
        RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_TIM2, ENABLE);
    }
    else if (TIMx == TIM3)
    {
        RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_TIM3, ENABLE);
    }
    else if (TIMx == TIM9)
    {
        RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_TIM9, ENABLE);
    }
}

/** TIMx → 是否为高级定时器(TIM1) */
static bool PWM_IsAdvTIM(TIM_Module* TIMx)
{
    return (TIMx == TIM1);
}

/** 通道号 → TIM_InitOcx */
static void PWM_InitOc(TIM_Module* TIMx, uint8_t ch, OCInitType* init)
{
    switch (ch)
    {
        case 1: TIM_InitOc1(TIMx, init); break;
        case 2: TIM_InitOc2(TIMx, init); break;
        case 3: TIM_InitOc3(TIMx, init); break;
        case 4: TIM_InitOc4(TIMx, init); break;
        default: break;
    }
}

/** 通道号 → TIM_ConfigOcxPreload */
static void PWM_ConfigOcPreload(TIM_Module* TIMx, uint8_t ch, uint16_t val)
{
    switch (ch)
    {
        case 1: TIM_ConfigOc1Preload(TIMx, val); break;
        case 2: TIM_ConfigOc2Preload(TIMx, val); break;
        case 3: TIM_ConfigOc3Preload(TIMx, val); break;
        case 4: TIM_ConfigOc4Preload(TIMx, val); break;
        default: break;
    }
}

/** 通道号 → TIM_SetCmpx */
static void PWM_SetCmp(TIM_Module* TIMx, uint8_t ch, uint32_t cmp)
{
    switch (ch)
    {
        case 1: TIM_SetCmp1(TIMx, cmp); break;
        case 2: TIM_SetCmp2(TIMx, cmp); break;
        case 3: TIM_SetCmp3(TIMx, cmp); break;
        case 4: TIM_SetCmp4(TIMx, cmp); break;
        default: break;
    }
}

/* ==================================================================================================================
 * TIM防呆: 仅允许N32L406当前资源表用到的PWM定时器
 * ================================================================================================================== */
#define MSP_PWM_TIM_CHECK(timx)  do {                                           \
    if ((timx) != TIM1 && (timx) != TIM2 && (timx) != TIM3 && (timx) != TIM9) { \
        assert_param(0);                                                         \
        return;                                                                   \
    }                                                                             \
} while(0)

/*******************************************************************************************************************
 * @brief           MSP_PWM_RCC_Init
 * @attention       PWM RCC初始化.
 * @author          zhuyongjun
 *******************************************************************************************************************/
static void MSP_PWM_RCC_Init(bool init)
{
    uint8_t i;
    for (i = 0; i < eMSP_PWM_Max; i++)
    {
        TIM_Module* TIMx = cgMSPPWMList[i].TIMx;
        MSP_PWM_TIM_CHECK(TIMx);

        if (init == 0)
        {
            TIM_DeInit(TIMx);
        }
        else
        {
            PWM_EnableTIMClock(TIMx);
        }
    }
}

/*******************************************************************************************************************
 * @brief           MSP_PWM_GPIO_Init
 * @attention       PWM GPIO初始化. Port→GPIOx由MSP_GPIO_GetPortBase转换, Pin→GPIO_PIN_x由位移换算.
 * @author          zhuyongjun
 *******************************************************************************************************************/
static void MSP_PWM_GPIO_Init(bool init)
{
    uint8_t i;
    for (i = 0; i < eMSP_PWM_Max; i++)
    {
        GPIO_Module* GPIOx = MSP_GPIO_GetPortBase(cgMSPPWMList[i].Port);
        uint32_t    Pin    = (uint32_t)(1u << cgMSPPWMList[i].Pin);

        if (init)
        {
            MSP_GPIO_Init_Pin(GPIOx, Pin, GPIO_MODE_AF_PP, GPIO_NO_PULL, cgMSPPWMList[i].AF);
        }
        else
        {
            MSP_GPIO_Init_Pin(GPIOx, Pin, GPIO_MODE_ANALOG, GPIO_NO_PULL, GPIO_NO_AF);
        }
    }
}

/*******************************************************************************************************************
 * @brief           MSP_PWM_DutyInit
 * @attention       PWM 按通道设置占空比(初始化用, 调用PWM_InitOc完整配置OC通道).
 * @author          zhuyongjun
 *******************************************************************************************************************/
static void MSP_PWM_DutyInit(eMSP_PWM_ENUM UserPWM, int16_t duty)
{
    if (duty > MSP_PWM_DUTY_MAX)
    {
        duty = MSP_PWM_DUTY_MAX;
    }
    if (duty < 0)
    {
        duty = 0;
    }

    TIM_Module* TIMx = cgMSPPWMList[UserPWM].TIMx;
    uint8_t     ch   = cgMSPPWMList[UserPWM].ChannelNum;

    OCInitType TIM_OCInitStructure;
    TIM_InitOcStruct(&TIM_OCInitStructure);
    TIM_OCInitStructure.OcMode      = TIM_OCMODE_PWM1;
    TIM_OCInitStructure.OutputState = TIM_OUTPUT_STATE_ENABLE;
    TIM_OCInitStructure.OcPolarity  = TIM_OC_POLARITY_HIGH;
    TIM_OCInitStructure.OcIdleState = TIM_OC_IDLE_STATE_SET;

    if (duty != 0)
    {
        if((SystemCoreClock / 100 / gsPWMFreq[UserPWM]) > 65535)
        {
            TIM_OCInitStructure.Pulse = SystemCoreClock / 1000 / gsPWMFreq[UserPWM] * duty / MSP_PWM_DUTY_MAX;
        }
        else if((SystemCoreClock / 10 / gsPWMFreq[UserPWM]) > 65535)
        {
            TIM_OCInitStructure.Pulse = SystemCoreClock / 100 / gsPWMFreq[UserPWM] * duty / MSP_PWM_DUTY_MAX;
        }
        else if((SystemCoreClock / 1 / gsPWMFreq[UserPWM]) > 65535)
        {
            TIM_OCInitStructure.Pulse = SystemCoreClock / 10 / gsPWMFreq[UserPWM] * duty / MSP_PWM_DUTY_MAX;
        }
        else
        {
            TIM_OCInitStructure.Pulse = SystemCoreClock / gsPWMFreq[UserPWM] * duty / MSP_PWM_DUTY_MAX;
        }
    }
    else
    {
        TIM_OCInitStructure.Pulse = 0;
    }

    PWM_InitOc(TIMx, ch, &TIM_OCInitStructure);
    PWM_ConfigOcPreload(TIMx, ch, TIM_OC_PRE_LOAD_ENABLE);
    gsPWMDuty[UserPWM] = duty;
}

/*******************************************************************************************************************
 * @brief           MSP_PWM_SetDuty
 * @attention       PWM 按通道设置占空比(运行时用, 直接写CCDAT寄存器).
 * @author          zhuyongjun
 *******************************************************************************************************************/
void MSP_PWM_SetDuty(eMSP_PWM_ENUM UserPWM, int16_t duty)
{
    uint16_t Pulse;

    if (duty > MSP_PWM_DUTY_MAX)
    {
        duty = MSP_PWM_DUTY_MAX;
    }
    if (duty < 0)
    {
        duty = 0;
    }

    if((SystemCoreClock / 100 / gsPWMFreq[UserPWM]) > 65535)
    {
        Pulse = SystemCoreClock / 1000 / gsPWMFreq[UserPWM] * duty / MSP_PWM_DUTY_MAX;
    }
    else if((SystemCoreClock / 10 / gsPWMFreq[UserPWM]) > 65535)
    {
        Pulse = SystemCoreClock / 100 / gsPWMFreq[UserPWM] * duty / MSP_PWM_DUTY_MAX;
    }
    else if((SystemCoreClock / 1 / gsPWMFreq[UserPWM]) > 65535)
    {
        Pulse = SystemCoreClock / 10 / gsPWMFreq[UserPWM] * duty / MSP_PWM_DUTY_MAX;
    }
    else
    {
        Pulse = SystemCoreClock / gsPWMFreq[UserPWM] * duty / MSP_PWM_DUTY_MAX;
    }

    PWM_SetCmp(cgMSPPWMList[UserPWM].TIMx, cgMSPPWMList[UserPWM].ChannelNum, Pulse);
    gsPWMDuty[UserPWM] = duty;
}

/*******************************************************************************************************************
 * @brief           MSP_PWM_GetDuty
 * @attention       PWM 按通道获取当前占空比.
 * @author          zhuyongjun
 *******************************************************************************************************************/
uint16_t MSP_PWM_GetDuty(eMSP_PWM_ENUM UserPWM)
{
    return gsPWMDuty[UserPWM];
}

/*******************************************************************************************************************
 * @brief           MSP_PWM_SetFreq
 * @attention       PWM 设置频率.
 * @author          zhuyongjun
 *******************************************************************************************************************/
void MSP_PWM_SetFreq(eMSP_PWM_ENUM UserPWM, uint32_t freq)
{
    if (freq > MSP_PWM_FREQ_HIGH)
    {
        freq = MSP_PWM_FREQ_HIGH;
    }
    else if (freq < MSP_PWM_FREQ_LOW)
    {
        freq = MSP_PWM_FREQ_LOW;
    }

    TIM_Module* TIMx = cgMSPPWMList[UserPWM].TIMx;

    TIM_TimeBaseInitType TIM_TimeBaseStructure;
    TIM_InitTimBaseStruct(&TIM_TimeBaseStructure);
    TIM_TimeBaseStructure.CntMode = TIM_CNT_MODE_UP;
    TIM_TimeBaseStructure.RepetCnt  = 0;
    TIM_TimeBaseStructure.ClkDiv    = TIM_CLK_DIV1;

    if((SystemCoreClock / 100 / freq) > 65535)
    {
        TIM_TimeBaseStructure.Prescaler = 1000;
        TIM_TimeBaseStructure.Period    = SystemCoreClock / 1000 / freq - 1;
    }
    else if((SystemCoreClock / 10 / freq) > 65535)
    {
        TIM_TimeBaseStructure.Prescaler = 100;
        TIM_TimeBaseStructure.Period    = SystemCoreClock / 100 / freq - 1;
    }
    else if((SystemCoreClock / 1 / freq) > 65535)
    {
        TIM_TimeBaseStructure.Prescaler = 10;
        TIM_TimeBaseStructure.Period    = SystemCoreClock / 10 / freq - 1;
    }
    else
    {
        TIM_TimeBaseStructure.Prescaler = 0;
        TIM_TimeBaseStructure.Period    = SystemCoreClock / freq - 1;
    }

    TIM_InitTimeBase(TIMx, &TIM_TimeBaseStructure);
    TIM_ConfigArPreload(TIMx, ENABLE);
    gsPWMFreq[UserPWM] = freq;
}

/*******************************************************************************************************************
 * @brief           MSP_PWM_GetFreq
 * @attention       PWM 按通道获取当前频率.
 * @author          zhuyongjun
 *******************************************************************************************************************/
uint32_t MSP_PWM_GetFreq(eMSP_PWM_ENUM UserPWM)
{
    return gsPWMFreq[UserPWM];
}

/*******************************************************************************************************************
 * @brief           MSP_PWM_Timer_Init
 * @attention       PWM 初始化定时器.
 * @author          zhuyongjun
 *******************************************************************************************************************/
static void MSP_PWM_Timer_Init(bool init)
{
    uint8_t i;
    for (i = 0; i < eMSP_PWM_Max; i++)
    {
        MSP_PWM_SetFreq(i, cgMSPPWMList[i].InitFreqHz);
    }
}

/*******************************************************************************************************************
 * @brief           MSP_PWM_Channel_Init
 * @attention       PWM 初始化通道.
 *                  参考官方PWM_Output例程: TIM1需要TIM_EnableCtrlPwmOutputs使能PWM输出
 * @author          zhuyongjun
 *******************************************************************************************************************/
static void MSP_PWM_Channel_Init(bool init)
{
    uint8_t i;
    for (i = 0; i < eMSP_PWM_Max; i++)
    {
        TIM_Module* TIMx = cgMSPPWMList[i].TIMx;

        if (init == 0)
        {
            TIM_Enable(TIMx, DISABLE);
            if (PWM_IsAdvTIM(TIMx))
            {
                TIM_EnableCtrlPwmOutputs(TIMx, DISABLE);
            }
        }
        else
        {
            if (PWM_IsAdvTIM(TIMx))
            {
                TIM_EnableCtrlPwmOutputs(TIMx, ENABLE);
            }
            TIM_Enable(TIMx, ENABLE);
        }
        MSP_PWM_DutyInit(i, cgMSPPWMList[i].InitDuty);
    }
}

/*******************************************************************************************************************
 * @brief      MSP_PWM_Init
 * @attention  用户PWM初始化.
 * @author     zhuyongjun
 *******************************************************************************************************************/
void MSP_PWM_Init(void)
{
    MSP_PWM_RCC_Init(true);
    MSP_PWM_GPIO_Init(true);
    MSP_PWM_Timer_Init(true);
    MSP_PWM_Channel_Init(true);
}

/*******************************************************************************************************************
 * @brief      MSP_PWM_DeInit
 * @attention  用户PWM反初始化.
 * @author     zhuyongjun
 *******************************************************************************************************************/
void MSP_PWM_DeInit(void)
{
    MSP_PWM_RCC_Init(false);
    MSP_PWM_GPIO_Init(false);
    MSP_PWM_Timer_Init(false);
    MSP_PWM_Channel_Init(false);
}

#endif
