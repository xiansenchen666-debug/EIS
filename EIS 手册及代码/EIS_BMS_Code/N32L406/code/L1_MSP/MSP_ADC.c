/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            MSP_ADC.c
 * @brief           ADC轮询采样模块
 * @details         改为轮询方式, MSP_ADC_Process每1ms轮询采样一个通道,
 *                  MSP_ADC_SampleNow提供阻塞式立即采样接口
 * @author          zhuyongjun@depower.com.cn
 * @version         V3.00
 * @date            2026-05-09
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#include "MSP_INIT_LIST.h"
#include "ProjectConfig.h"

const uint8_t gMspADC_Ver = (1);// 模块版本号

#ifdef MSP_USED_MODULE_ADC

static uint16_t gADCValue[eMSP_ADC_Max];       // 各通道最新采样值
static bool     gADCValueValid[eMSP_ADC_Max];  // 各通道缓存是否来自成功转换
static uint8_t  gADCPollIndex = 0;              // 当前轮询通道索引
static bool     gADCReady;

#define MSP_ADC_READY_TIMEOUT_MS       (10u)
#define MSP_ADC_CAL_TIMEOUT_MS         (10u)
#define MSP_ADC_CONVERSION_TIMEOUT_MS  (2u)
#define MSP_ADC_WAIT_SPIN_LIMIT        (200000u)

/*******************************************************************************************************************
 * @brief           MSP_ADC_Init
 * @attention       ADC初始化 - 轮询方式(参考N32G033 ADC_SingleRead例程)
 * @author          zhuyongjun
 *******************************************************************************************************************/
void MSP_ADC_Init(void)
{
    uint8_t i;
    uint32_t start_tick;
    uint32_t spins;

    gADCReady = false;
    gADCPollIndex = 0u;
    for (i = 0u; i < eMSP_ADC_Max; i++)
    {
        gADCValue[i] = 0u;
        gADCValueValid[i] = false;
    }

    /* 使能ADC时钟 */
    RCC_EnableAHBPeriphClk(RCC_AHB_PERIPH_ADC, ENABLE);

    /* ADC时钟配置 */
    ADC_ConfigClk(ADC_CTRL3_CKMOD_AHB, RCC_ADCHCLK_DIV16);

    /* 初始化所有ADC通道对应的GPIO为模拟输入 */
    for (i = 0; i < eMSP_ADC_Max; i++)
    {
        MSP_GPIO_Init_Pin(MSP_GPIO_GetPortBase(cgMSPADCList[i].port), MSP_GPIO_PinMaskFromNum(cgMSPADCList[i].pin),
                          GPIO_MODE_ANALOG, GPIO_NO_PULL, GPIO_NO_AF);
    }

    /* ADC基础配置 - 单次转换模式 */
    ADC_InitType ADC_InitStructure;
    ADC_DeInit(ADC);
    ADC_InitStruct(&ADC_InitStructure);
    ADC_InitStructure.MultiChEn      = DISABLE;
    ADC_InitStructure.ContinueConvEn = DISABLE;
    ADC_InitStructure.ExtTrigSelect  = ADC_EXT_TRIGCONV_NONE;
    ADC_InitStructure.DatAlign       = ADC_DAT_ALIGN_R;
    ADC_InitStructure.ChsNumber      = 1U;
    ADC_Init(ADC, &ADC_InitStructure);

    /* 使能ADC */
    ADC_Enable(ADC, ENABLE);
    /* 等待ADC就绪 */
    start_tick = sys_gettick();
    spins = 0u;
    while (ADC_GetFlagStatusNew(ADC, ADC_FLAG_RDY) == RESET)
    {
        if (((uint32_t)(sys_gettick() - start_tick) >= MSP_ADC_READY_TIMEOUT_MS) ||
            (++spins >= MSP_ADC_WAIT_SPIN_LIMIT))
        {
            ADC_Enable(ADC, DISABLE);
            return;
        }
    }

    ADC_StartCalibration(ADC);
    start_tick = sys_gettick();
    spins = 0u;
    while (ADC_GetCalibrationStatus(ADC) != RESET)
    {
        if (((uint32_t)(sys_gettick() - start_tick) >= MSP_ADC_CAL_TIMEOUT_MS) ||
            (++spins >= MSP_ADC_WAIT_SPIN_LIMIT))
        {
            ADC_Enable(ADC, DISABLE);
            return;
        }
    }

    gADCReady = true;
}

/*******************************************************************************************************************
 * @brief           MSP_ADC_DeInit
 * @attention       ADC反初始化
 * @author          zhuyongjun
 *******************************************************************************************************************/
void MSP_ADC_DeInit(void)
{
    uint8_t i;

    gADCReady = false;
    ADC_EnableSoftwareStartConv(ADC, DISABLE);
    ADC_Enable(ADC, DISABLE);
    for (i = 0u; i < eMSP_ADC_Max; i++)
    {
        gADCValueValid[i] = false;
    }
    RCC_EnableAHBPeriphClk(RCC_AHB_PERIPH_ADC, DISABLE);
}

/*******************************************************************************************************************
 * @brief           MSP_ADC_SampleChannel
 * @attention       阻塞式采样指定ADC通道, 返回采样值
 * @param           ADC_Channel: ADC通道号(ADC_CH_x 或 ADC_Channel_xx_Pxx)
 * @return          12位ADC采样值
 * @author          zhuyongjun
 *******************************************************************************************************************/
static bool MSP_ADC_SampleChannel(uint8_t ADC_Channel, uint16_t *value)
{
    uint16_t dat;
    uint32_t start_tick;
    uint32_t spins = 0u;

    if (!gADCReady || (value == NULL))
    {
        return false;
    }

    ADC_ClearFlag(ADC, ADC_FLAG_ENDCA);
    ADC_ClearFlag(ADC, ADC_FLAG_STR);
    ADC_ConfigRegularChannel(ADC, ADC_Channel, 1, ADC_SAMP_TIME_55CYCLES5);
    ADC_EnableSoftwareStartConv(ADC, ENABLE);
    start_tick = sys_gettick();
    while (ADC_GetFlagStatus(ADC, ADC_FLAG_ENDCA) == RESET)
    {
        if (((uint32_t)(sys_gettick() - start_tick) >= MSP_ADC_CONVERSION_TIMEOUT_MS) ||
            (++spins >= MSP_ADC_WAIT_SPIN_LIMIT))
        {
            ADC_EnableSoftwareStartConv(ADC, DISABLE);
            ADC_ClearFlag(ADC, ADC_FLAG_ENDCA);
            ADC_ClearFlag(ADC, ADC_FLAG_STR);
            return false;
        }
    }
    dat = ADC_GetDat(ADC);
    ADC_EnableSoftwareStartConv(ADC, DISABLE);
    ADC_ClearFlag(ADC, ADC_FLAG_ENDCA);
    ADC_ClearFlag(ADC, ADC_FLAG_STR);

    *value = dat;
    return true;
}

/*******************************************************************************************************************
 * @brief           MSP_ADC_Process
 * @attention       ADC轮询处理函数, 每1ms调用一次, 每次采样一个通道
 *                  多通道时分时轮询, 避免一次性采样所有通道造成阻塞
 * @author          zhuyongjun
 *******************************************************************************************************************/
void MSP_ADC_Process(void)
{
    uint16_t value;

    if (eMSP_ADC_Max == 0) return;

    if (MSP_ADC_SampleChannel(cgMSPADCList[gADCPollIndex].ADC_Channel, &value))
    {
        gADCValue[gADCPollIndex] = value;
        gADCValueValid[gADCPollIndex] = true;
    }
    else
    {
        gADCValueValid[gADCPollIndex] = false;
    }

    gADCPollIndex++;
    if (gADCPollIndex >= eMSP_ADC_Max)
    {
        gADCPollIndex = 0;
    }
}

/*******************************************************************************************************************
 * @brief           MSP_ADC_Get
 * @attention       按照用户通道号获取当前ADC采样值
 * @author          zhuyongjun
 *******************************************************************************************************************/
uint16_t MSP_ADC_Get(eMSP_ADC_ENUM UserADC)
{
    if ((uint8_t)UserADC >= eMSP_ADC_Max) return 0;
    if (!gADCValueValid[UserADC]) return 0;
    return gADCValue[UserADC];
}

/*******************************************************************************************************************
 * @brief           MSP_ADC_SampleNow
 * @attention       阻塞式立即采样指定通道, 返回采样值
 *                  适用于需要实时获取某个通道ADC值的场景, 不受Process轮询周期限制
 * @param           UserADC: 用户通道枚举(eMSP_ADC_ENUM)
 * @return          12位ADC采样值
 * @author          zhuyongjun
 *******************************************************************************************************************/
bool MSP_ADC_SampleNow(eMSP_ADC_ENUM UserADC, uint16_t *value)
{
    uint16_t sample;

    if (((uint8_t)UserADC >= eMSP_ADC_Max) || (value == NULL))
    {
        return false;
    }

    if (!MSP_ADC_SampleChannel(cgMSPADCList[UserADC].ADC_Channel, &sample))
    {
        gADCValueValid[UserADC] = false;
        return false;
    }

    gADCValue[UserADC] = sample;
    gADCValueValid[UserADC] = true;
    *value = sample;
    return true;
}

#endif
