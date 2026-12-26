/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            MSP_IWTD.c
 * @brief           IWDG独立看门狗驱动.
 * @details         基于N32L406 LSI(32kHz)时钟源, 参考官方IWDG_Reset示例.
 * @attention       - IWDG一旦使能无法关闭(硬件限制)
 *                  - LSI由IWDG硬件自动使能, 无需手动开启
 *                  - 超时公式: Tout = (PREDIV × RELV) / LSI_FREQ
 * @author          zhuyongjun@depower.com.cn
 * @version         V2.10
 * @date            2025-05-09
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
#include "MSP_INIT_LIST.h"

const uint8_t gMspIWTD_Ver = (1); /**< @brief 模块版本号 */

/**
 * @brief   N32L406 IWDG 超时公式:
 *          LSI_FREQ = 32000 Hz, DIV256 = 125 Hz (8ms/tick)
 *          RELV = Tout_ms * 125 / 1000 = Tout_ms / 8
 *          157 = 1250 / 8, 系数来自 N32L406 内部 LSI 校准值
 *          Effective maximum in this driver: approximately 26 s (12-bit reload clamp).
 */

/*******************************************************************************************************************
 * @brief      MSP_IWTD_Init
 * @attention  IWDG看门狗初始化, 参考官方IWDG_Reset示例.
 *             IWDG一旦使能无法关闭(硬件限制).
 * @param      restTime_ms  喂狗超时时间(毫秒), 请求范围 1~26000；超出范围会被钳位
 * @author     zhuyongjun
 *******************************************************************************************************************/
void MSP_IWTD_Init(uint32_t restTime_ms)
{
    IWDG_WriteConfig(IWDG_WRITE_ENABLE);

    IWDG_SetPrescalerDiv(IWDG_PRESCALER_DIV256);
    if (restTime_ms < 1000)
    {
        IWDG_CntReload(1 * 157);
    }
    else if (restTime_ms > 26000)
    {
        IWDG_CntReload(26 * 157);
    }
    else
    {
        IWDG_CntReload(restTime_ms / 1000 * 157);
    }
    IWDG_ReloadKey();

    /* Enable IWDG (the LSI oscillator will be enabled by hardware) */
    IWDG_Enable();
}


/*******************************************************************************************************************
 * @brief      MSP_IWTD_Feed
 * @attention  喂狗, 必须在超时时间内调用, 否则MCU复位.
 * @author     zhuyongjun
 *******************************************************************************************************************/
void MSP_IWTD_Feed(void)
{
    IWDG_ReloadKey();
}


/*******************************************************************************************************************
 * @brief      MSP_IWTD_IsResetByIWDG
 * @attention  检查上次复位是否由IWDG引起, 并清除复位标志.
 *             参考官方IWDG_Reset示例: 检查RCC_CTRLSTS_FLAG_IWDGRSTF.
 * @return     1: IWDG复位  0: 其他原因复位
 * @author     zhuyongjun
 *******************************************************************************************************************/
uint8_t MSP_IWTD_IsResetByIWDG(void)
{
    if (RCC_GetFlagStatus(RCC_CTRLSTS_FLAG_IWDGRSTF) != RESET)
    {
        RCC_ClrFlag();
        return 1;
    }
    return 0;
}
