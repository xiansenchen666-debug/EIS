/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            BSP_TYPE.h
 * @brief           None.
 * @details         no details
 * @attention       no attention
 * @author          zhuyongjun@depower.com.cn
 * @version         V2.00
 * @date            2024-11-23
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
 
#ifndef __BSP_TYPE_H__
#define __BSP_TYPE_H__

#include "MSP_INIT_LIST.h"

typedef struct
{
    uint8_t (*GetKeyLevelFunc)(void);   // 物理按键GPIO枚举号/虚拟按键定义函数
    uint8_t KeyPressLevel;              // 认为是按下按键的值
    uint8_t PressShortStartEvent;       // 短按开始事件
    uint8_t PressShortUPEvent;          // 短按抬起事件
    uint8_t PressLongStartEvent;        // 长按开始事件
    uint8_t PressLongUPEvent;           // 长按抬起事件
}tBSP_KEY_LIST;



#endif