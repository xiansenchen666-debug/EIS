/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            fsmkernel.c
 * @brief           裸机状态机内核 — 通过 SoftTimer 定时驱动
 * @details         使用 lwrb 环形队列管理事件, CMSIS __disable_irq/__enable_irq 保护临界区
 *                  调用方式:
 *                    1. fsm_Init() — 初始化事件队列, 在硬件初始化阶段调用
 *                    2. 在 SoftTimer 列表中注册 fsm_Process (周期 = FSM_TIMER_INTERVAL ms)
 * @author          zhuyongjun@depower.com.cn
 * @version         V2.00
 * @date            2024-02-14
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#include "ProjectConfig.h"

#include "fsmkernel.h"
#include "lwrb.h"

#undef DBG_LEVEL
#undef DBG_SECTION_NAME
#define DBG_LEVEL DBG_INFO
#define DBG_SECTION_NAME  "fsmkernal"
#include <rtdbg.h>

const uint8_t gFSM_Ver = (1);// 模块版本号
/*
    定时触发事件,记录上次触发时间.
*/
static uint32_t gsFSM_Timer_Lasttick[FsmTimer_Sum];

static lwrb_t  gEvent_RingBuf;
static uint8_t gEvent_Buf[FSM_EVENT_BUFLEN];

eFsmState_t fsm_current = FsmState_PowerOn;
eFsmStep_t  fsm_step    = FsmStep_Entry;
eFsmState_t fsm_target  = FsmState_PowerOn;
eFsmState_t fsm_last    = FsmState_PowerOn;

static uint32_t u32CurrentFsmHoldTime = 0;

/*******************************************************************************************************************
 * @brief      fsm_Init
 *******************************************************************************************************************/
void fsm_Init(void)
{
    if (lwrb_init(&gEvent_RingBuf, gEvent_Buf, sizeof(gEvent_Buf)) == 0)
    {
        LOG_E("Create event buffer fail!\n");
    }
}

/*******************************************************************************************************************
 * @brief      fsmGetEvent
 * @attention  Get the event from the event queue and clear it after calling the function.
 * @author     zhuyongjun
 *******************************************************************************************************************/
static eFsmEvent_t fsmGetEvent(void)
{
    uint8_t getevent = Event_None;
    uint32_t primask = __get_PRIMASK();

    __disable_irq();
    lwrb_read(&gEvent_RingBuf, &getevent, 1);
    if (primask == 0u)
    {
        __enable_irq();
    }
    return (eFsmEvent_t)getevent;
}

/*******************************************************************************************************************
 * @brief      fsmTrigerEvent
 * @attention  Populate events to the event queue.
 * @author     zhuyongjun
 *******************************************************************************************************************/
void fsmTrigerEvent(eFsmEvent_t setevent)
{
    uint8_t peekevent = Event_None;
    uint32_t primask = __get_PRIMASK();

    __disable_irq();
    lwrb_peek(&gEvent_RingBuf, 0, &peekevent, 1);
    if (peekevent != setevent)
    {
        lwrb_write(&gEvent_RingBuf, &setevent, 1);
    }
    if (primask == 0u)
    {
        __enable_irq();
    }
}

/*******************************************************************************************************************
 * @brief      fsmfindlist
 * @attention  Find the following label in the gFFL list
 * @author     zhuyongjun
 *******************************************************************************************************************/
static eFsmState_t fsmfindlist(eFsmState_t u8TargetState)
{
    for (unsigned char i = 0; i < FsmState_Sum; i++)
    {
        if (gFFL[i].FsmNumber == u8TargetState)
        {
            return (eFsmState_t)i;
        }
    }

    return FsmState_PowerOn;
}

/*******************************************************************************************************************
 * @brief      fsmTransformState
 * @attention  Switch state machine interface function(do not used in fsmentry or fsmexit function.)
 * @author     zhuyongjun
 *******************************************************************************************************************/
void fsmTransformState(eFsmState_t u8TargetState)
{
    // do not used in fsmentry or fsmexit function.
    if (fsm_step != FsmStep_Run) return; // 仅在Run步骤允许转换
    fsm_target = u8TargetState;
    fsm_step = FsmStep_Exit;
    fsm_last = fsm_current;
}

/*******************************************************************************************************************
 * @brief      fsmGetTargetState
 * @attention  获取即将跳转的状态,主要是为了能在exit时区分不同跳转状态处理.
 * @author     zhuyongjun
 *******************************************************************************************************************/
eFsmState_t fsmGetTargetState(void)
{
    return fsm_target ;
}

/*******************************************************************************************************************
 * @brief      fsmGetLastState
 * @attention  获取上次的状态,主要是为了能在entry时区分不同跳转状态处理.
 * @author     zhuyongjun
 *******************************************************************************************************************/
eFsmState_t fsmGetLastState(void)
{
    return fsm_last ;
}

/*******************************************************************************************************************
 * @brief      fsmGetState
 * @attention  Get the current state machine number
 * @author     zhuyongjun
 *******************************************************************************************************************/
eFsmState_t fsmGetState(void)
{
    return fsm_current ;
}

/*******************************************************************************************************************
 * @brief      PeekCurrentFsmHoldTime
 * @attention  Get the current state machine hold time ms
 * @author     zhuyongjun
 *******************************************************************************************************************/
uint32_t PeekCurrentFsmHoldTime(void)
{
    return u32CurrentFsmHoldTime;
}

/*******************************************************************************************************************
 * @brief      fsmTimerClear
 * @attention  Restore timer trig
 * @author     zhuyongjun
 *******************************************************************************************************************/
static void fsmTimerClear(void)
{
    uint8_t i;
    for(i=0;i<FsmTimer_Sum;i++)
    {
        gsFSM_Timer_Lasttick[i] = 0;
    }
}

/*******************************************************************************************************************
 * @brief      fsmTimerProcess
 * @attention  FSM timer process core
 * @author     zhuyongjun
 *******************************************************************************************************************/
static void fsmTimerProcess(void)
{
    uint8_t i;
    for(i=0;i<FsmTimer_Sum;i++)
    {
        // 状态机对不上,并且不是全状态触发
        if((gFTTL[i].trig_state != fsmGetState()) && (gFTTL[i].trig_state != FsmState_Sum))
        {
            continue;
        }

        // 单次触发并且已触发
        if((gFTTL[i].trig_single_flag == true) && (gsFSM_Timer_Lasttick[i] != 0))
        {
            continue;
        }
        
        // 未到触发时间
        if((PeekCurrentFsmHoldTime() - gsFSM_Timer_Lasttick[i]) < gFTTL[i].trig_timer_ms)
        {
            continue;
        }
        
        // 触发事件并记录时间
        fsmTrigerEvent(gFTTL[i].trig_event);
        gsFSM_Timer_Lasttick[i] = PeekCurrentFsmHoldTime();
    }
}

/*******************************************************************************************************************
 * @brief      fsm_Process
 * @attention  由 SoftTimer 每 FSM_TIMER_INTERVAL(10ms) 调用一次.
 *             Entry → 消费所有事件(Run) → Exit(若发生状态跳转)
 * @author     zhuyongjun
 *******************************************************************************************************************/
void fsm_Process(void)
{
    unsigned char findcount = fsmfindlist(fsm_current);
    uint8_t getevent;

    switch (fsm_step)
    {
        case FsmStep_Entry:
        {
            u32CurrentFsmHoldTime = 0;/* Clear the last status timer */
            
            fsmTimerClear();/* Restore fsm timer trig */
            
            if (gFFL[findcount].pEntryFunction != NULL)
            {
                gFFL[findcount].pEntryFunction();/* Execute state machine entry function */
            }
            LOG_I("Entry %s.\n", gFFL[findcount].pFsmName);
            fsm_step = FsmStep_Run;
        }
        break;

        case FsmStep_Run:
        {
            u32CurrentFsmHoldTime += FSM_TIMER_INTERVAL;/* Record the current running time */
            fsmTimerProcess();
            
            while (1)
            {
                getevent = fsmGetEvent();
                if (gFFL[findcount].pRunFunction != NULL)
                {
                    // 无论有没有事件,都需要先执行run钩子函数
                    if (fsm_target == gFFL[findcount].FsmNumber)
                    {
                        gFFL[findcount].pRunFunction(getevent);/* Execute state machine running function */
                    }
                    else
                    {
                        break;
                    }
                }
                
                // 此处判断,若已经把所有事件出队处理完毕,则跳出循环等下一周期执行
                if (getevent == Event_None)
                {
                    break;
                }
            }
        }
        break;

        case FsmStep_Exit:
        {
            if (gFFL[findcount].pExitFunction != NULL)
            {
                gFFL[findcount].pExitFunction();/* Execute state machine exit function */
            }
            fsm_current = fsm_target;
            fsm_step = FsmStep_Entry;
        }
        break;

        default:
            break;
    }
}
