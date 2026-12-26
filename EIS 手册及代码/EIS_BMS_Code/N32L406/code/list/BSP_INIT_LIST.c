/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            BSP_INIT_LIST.c
 * @brief           None.
 * @details         no details
 * @attention       no attention
 * @author          zhuyongjun@depower.com.cn
 * @version         V2.00
 * @date            2024-11-23
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#include "BSP_INIT_LIST.h"
#ifdef BSP_USED_MODULE_KEY
#include "BSP_KEY.h"
#endif
#include "fsmkernel.h"

#ifdef BSP_USED_MODULE_KEY
/*******************************************************************************************************************
 * @brief      cgBSPKEYList
 * @attention  按键定义表.
 *             GetKeyLevelFunc: MSP GPIO 枚举号 (≤255 时为 GPIO 索引, 自动调用 MSP_GPIO_Read)
 *             KeyPressLevel:   按键按下时的 GPIO 电平 (0=低有效)
 *             PressShort*Long*: FSM 事件, 短按/长按按下/抬起时触发
 * @author     zhuyongjun
 *******************************************************************************************************************/
const tBSP_KEY_LIST cgBSPKEYList[eBSP_KEY_MAX] =
{
};
#endif

