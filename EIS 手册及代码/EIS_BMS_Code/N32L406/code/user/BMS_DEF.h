/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            BMS_DEF.h
 * @brief           BMS 级配置参数
 * @attention       no attention
 * @author          zhuyongjun@depower.com.cn
 * @version         V2.00
 * @date            2024-02-15
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#ifndef __BMS_DEF_H__
#define __BMS_DEF_H__

// <<< Use Configuration Wizard in Context Menu >>>

#define DEBUG

#define ENTRY_SLEEP_TIME (600*1000)
#define IDLE_HOLD_TIMEOUT (ENTRY_SLEEP_TIME)
#define COMM_IDLE_TIMEOUT (ENTRY_SLEEP_TIME)
#define KEY_IDLE_TIMEOUT (ENTRY_SLEEP_TIME)
#define NORMAL_LEAST_HOLDTIME (ENTRY_SLEEP_TIME)

#define ENTRY_SHUTDOWN_TIME (60*1000)
#define NORMAL_SUV_SHUTDOWN_TIMEOUT (ENTRY_SHUTDOWN_TIME)
#define NORMAL_ENTRY_SHUTDOWN_HOLDTIME (ENTRY_SHUTDOWN_TIME)
#define LONGWAKE_SHUTDOWN_VOLTAGE (2800)

// <o>BMS Modecheck current threshold<0-2000>
//  <i>BMS充放电状态判断电流阈值 Default: 200
#define BMS_MODECHECK_CURRENT_THRESHOLD (200)

// <<< end of configuration section >>>
#endif
