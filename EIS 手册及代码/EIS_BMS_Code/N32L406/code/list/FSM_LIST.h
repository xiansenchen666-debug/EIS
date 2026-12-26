/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            FSM_LIST.h
 * @brief           None.
 * @details         no details
 * @attention       no attention
 * @author          zhuyongjun@depower.com.cn
 * @version         V2.00
 * @date            2024-12-12
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
#ifndef __FSM_LIST__
#define __FSM_LIST__

#define FSM_EVENT_BUFLEN (32)

#define FSM_TIMER_INTERVAL (10)			// 10 ms execution cycle
                
/**
  * @enum     eFsmEvent_t
  * @brief    User event enumeration
  * @details  None
  */
typedef enum
{
    Event_None = 0,
    Event_Delay_1s,
    Event_Timer_10s,
    Event_KEY_ShortPress,
    Event_KEY_ShortUp,
    Event_KEY_LongPress,
    Event_KEY_LongUp,
    Event_INT_CHGIN,
    Event_Protect_Enter,
    Event_Protect_Release,
    Event_Sum,
} eFsmEvent_t;

/**
  * @enum     eFsmState_t
  * @brief    User state machine enumeration
  * @details  None
  */
typedef enum
{
	FsmState_PowerOn 		= 0,
    FsmState_Sum,
} eFsmState_t;

/**
  * @enum     eFsmTimer_t
  * @brief    User state machine timer enumeration
  * @details  None
  */
typedef enum
{
    FsmTimer_Delay1s = 0,
    FsmTimer_Timer10s,
    FsmTimer_Sum,
} eFsmTimer_t;

#endif

