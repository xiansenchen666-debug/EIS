/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            BSP_KEY.c
 * @brief           None.
 * @details         no details
 * @attention       no attention
 * @author          zhuyongjun@depower.com.cn
 * @version         V2.00
 * @date            2024-02-23
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
#include "BSP_INIT_LIST.h"
#include "fsmkernel.h"

const uint8_t gBspKEY_Ver = (1);// 模块版本号
typedef enum
{
    eKeyState_None = 0,     // 无按下
    eKeyState_ShortStart,   // 短按判定,超过BSP_KEY_SHORT_STARTTIME则触发短按按下事件,跳转long start判断状态
    eKeyState_LongStart,    // 长按判定,超过BSP_KEY_LONG_STARTTIME则触发常按按下事件,跳转long press状态
    eKeyState_LongPress,    // 此处不再进行后续判定,等待释放
    eKeyState_Release,      // 释放状态,通过tick判断短按释放还是长按释放
}eKeyState;

#ifdef BSP_USED_MODULE_KEY

static eKeyState gsKeyState[eBSP_KEY_MAX];
static uint32_t gsKeyStartTick[eBSP_KEY_MAX];

#include "MSP_GPIO.h"
#include "BSP_KEY.h"

/*******************************************************************************************************************
 * @brief           BSP_KEY_ReadValue
 * @attention       获取按键值,若为物理按键则返回GPIO读取值,若为虚拟按键则返回接口函数返回值.
 * @author          zhuyongjun
 *******************************************************************************************************************/
static uint8_t BSP_KEY_ReadValue(eBSP_KEY_ENUM keynum)
{
    if(((uint32_t)(cgBSPKEYList[keynum].GetKeyLevelFunc)) <= 255)
    {
        return MSP_GPIO_Read((eMSP_GPIO_ENUM)cgBSPKEYList[keynum].GetKeyLevelFunc);
    }
    else
    {
        return cgBSPKEYList[keynum].GetKeyLevelFunc();
    }
}

/*******************************************************************************************************************
 * @brief           BSP_KEY_Init
 * @attention       按键初始化.
 * @author          zhuyongjun
 *******************************************************************************************************************/
void BSP_KEY_Init(void)
{
    uint8_t i;
    
    for(i=0;i<eBSP_KEY_MAX;i++)
    {
        // 如果非虚拟按键,对其GPIO初始化
        if(((uint32_t)(cgBSPKEYList[i].GetKeyLevelFunc)) <= 255)
        {
            MSP_GPIO_Init((eMSP_GPIO_ENUM)cgBSPKEYList[i].GetKeyLevelFunc);
        }
        gsKeyState[i] = eKeyState_None;
    }
}

/*******************************************************************************************************************
 * @brief           BSP_KEY_DeInit
 * @attention       按键反初始化.
 * @author          zhuyongjun
 *******************************************************************************************************************/
void BSP_KEY_DeInit(void)
{
    uint8_t i;
    
    for(i=0;i<eBSP_KEY_MAX;i++)
    {
        // 如果非虚拟按键,对其GPIO反初始化
        if(((uint32_t)(cgBSPKEYList[i].GetKeyLevelFunc)) <= 255)
        {
            MSP_GPIO_DeInit((eMSP_GPIO_ENUM)cgBSPKEYList[i].GetKeyLevelFunc);
        }
    }
}
/*******************************************************************************************************************
 * @brief           BSP_KEY_Service
 * @attention       按键扫描服务,需要10毫秒调用一次.
 * @author          zhuyongjun
 *******************************************************************************************************************/
void BSP_KEY_Service(void)
{
    uint8_t i;
    
    for(i=0;i<eBSP_KEY_MAX;i++)
    {
        switch(gsKeyState[i])
        {
            case eKeyState_None:
                if(BSP_KEY_ReadValue(i) == cgBSPKEYList[i].KeyPressLevel)
                {
                    gsKeyStartTick[i] = sys_gettick();
                    gsKeyState[i] = eKeyState_ShortStart;
                }
            break;
                
            case eKeyState_ShortStart:
                if(BSP_KEY_ReadValue(i) != cgBSPKEYList[i].KeyPressLevel)
                {
                    gsKeyState[i] = eKeyState_None;
                    break;
                }
                
                if((sys_gettick() - gsKeyStartTick[i]) >= BSP_KEY_SHORT_STARTTIME)
                {
                    gsKeyState[i] = eKeyState_LongStart;
                    if(cgBSPKEYList[i].PressShortStartEvent != Event_None)
                    {
                        fsmTrigerEvent(cgBSPKEYList[i].PressShortStartEvent);
                    }
                }
            break;
                
            case eKeyState_LongStart:
                if(BSP_KEY_ReadValue(i) != cgBSPKEYList[i].KeyPressLevel)
                {
                    gsKeyState[i] = eKeyState_Release;
                    break;
                }
                if((sys_gettick() - gsKeyStartTick[i]) >= BSP_KEY_LONG_STARTTIME)
                {
                    gsKeyState[i] = eKeyState_LongPress;
                    if(cgBSPKEYList[i].PressLongStartEvent != Event_None)
                    {
                        fsmTrigerEvent(cgBSPKEYList[i].PressLongStartEvent);
                    }
                }
            break;
                
            case eKeyState_LongPress:
                if(BSP_KEY_ReadValue(i) != cgBSPKEYList[i].KeyPressLevel)
                {
                    gsKeyState[i] = eKeyState_Release;
                    break;
                }
            break;
                
            case eKeyState_Release:
                if((sys_gettick() - gsKeyStartTick[i]) >= BSP_KEY_LONG_STARTTIME)
                {
                    if(cgBSPKEYList[i].PressLongUPEvent != Event_None)
                    {
                        fsmTrigerEvent(cgBSPKEYList[i].PressLongUPEvent);
                    }
                }
                else
                {
                    if(cgBSPKEYList[i].PressShortUPEvent != Event_None)
                    {
                        fsmTrigerEvent(cgBSPKEYList[i].PressShortUPEvent);
                    }
                }
                gsKeyState[i] = eKeyState_None;
            break;
            
            default:
                gsKeyState[i] = eKeyState_None;
            break;
        }
    }
}

#endif