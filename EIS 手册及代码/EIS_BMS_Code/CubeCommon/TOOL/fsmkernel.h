/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            fsmkernel.h
 * @brief           None.
 * @details         no details
 * @attention       no attention
 * @author          zhuyongjun@depower.com.cn
 * @version         V2.00
 * @date            2024-02-14
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
#ifndef _FSMKERNEL_H_
#define _FSMKERNEL_H_

#include <stdint.h>
#include "FSM_LIST.h"

/**
  * @enum     eFsmStep_t
  * @brief    Enumeration of state machine execution steps
  * @details  None
  */
typedef enum
{
    FsmStep_Entry 		    = 0,
    FsmStep_Run 			= 1,
    FsmStep_Exit 			= 2,
} eFsmStep_t;

/**
  * @struct   tFsmFunctionList_t
  * @brief    Basic data structure of state machine
  * @details  None
  */
typedef struct
{
    eFsmState_t FsmNumber;

    char* pFsmName;

    void (*pEntryFunction)(void);

    void (*pRunFunction)(unsigned char event);

    void (*pExitFunction)(void);

} tFsmFunctionList_t;

/**
  * @struct   tFsmTimerTrigList_t
  * @brief    进入状态机后指定时间触发特定事件,可以单次触发或循环触发
  * @details  None
  */
typedef struct
{
    const uint32_t trig_timer_ms;         // 触发时间
    const uint8_t trig_event;             // 触发事件
    const uint8_t trig_single_flag;       // 只触发单次标志
    const uint8_t trig_state;             // 指定触发状态机,若为FsmState_Sum则是所有状态机下均触发
} tFsmTimerTrigList_t;

#define FSM_DEF(state_name) \
                {.FsmNumber = FsmState_##state_name,\
                .pFsmName = "FsmState_"#state_name,\
                .pEntryFunction = fsm##state_name##_Entry,\
                .pRunFunction = fsm##state_name##_Run,\
                .pExitFunction = fsm##state_name##_Exit,}
                
extern const tFsmFunctionList_t gFFL[FsmState_Sum];
extern const tFsmTimerTrigList_t gFTTL[FsmTimer_Sum];
extern void fsm_Init(void);
extern void fsm_Process(void);
/*******************************************************************************************************************
 * @brief      fsmTrigerEvent
 * @attention  Populate events to the event queue.
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern void fsmTrigerEvent(eFsmEvent_t setevent);
/*******************************************************************************************************************
 * @brief      fsmGetTargetState
 * @attention  获取即将跳转的状态,主要是为了能在exit时区分不同跳转状态处理.
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern eFsmState_t fsmGetTargetState(void);
/*******************************************************************************************************************
 * @brief      fsmGetLastState
 * @attention  获取上次的状态,主要是为了能在entry时区分不同跳转状态处理.
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern eFsmState_t fsmGetLastState(void);
/*******************************************************************************************************************
 * @brief      fsmGetState
 * @attention  Get the current state machine number
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern eFsmState_t fsmGetState(void);
/*******************************************************************************************************************
 * @brief      fsmTransformState
 * @attention  Switch state machine interface function(do not used in fsmentry or fsmexit function.)
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern void fsmTransformState(eFsmState_t u8TargetState);
/*******************************************************************************************************************
 * @brief      PeekCurrentFsmHoldTime
 * @attention  Get the current state machine hold time ms
 * @author     zhuyongjun
 *******************************************************************************************************************/
extern uint32_t PeekCurrentFsmHoldTime(void);


#endif
