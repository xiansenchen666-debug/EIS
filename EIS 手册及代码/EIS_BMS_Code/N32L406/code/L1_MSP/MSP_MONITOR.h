/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            MSP_MONITOR.h
 * @brief           系统监控模块 — 主循环阻塞检测
 * @details         复用MSP_TIM模块的TIM4自由运行计数器测量主循环周期,
 *                  每MSP_MONITOR_REPORT_COUNT次采样输出统计报告.
 *                  输出: 平均延时 / 最大延时 / 阻塞率 / 阻塞次数
 * @author          zhuyongjun@depower.com.cn
 * @version         V5.00
 * @date            2025-05-09
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
#ifndef _MSP_MONITOR_H_
#define _MSP_MONITOR_H_

#include "MSP_DEF.h"
#ifdef MSP_USED_MODULE_MONITOR

/*******************************************************************************************************************
 * @brief      监控统计数据结构
 *******************************************************************************************************************/
typedef struct {
    uint32_t max_loop_us;       // 本窗口最大主循环耗时 (us)
    uint32_t loop_count;        // 本窗口主循环总次数
    uint32_t block_count;       // 本窗口阻塞事件数 (超过阈值)
    uint32_t max_loop_us_all;   // 全局历史最大主循环耗时 (us), 不清零
} tMonitorStats;

extern tMonitorStats gMonitorStats;

/*******************************************************************************************************************
 * @brief      MSP_MONITOR_Init
 * @attention  记录TIM4初始CNT值(无需独立初始化定时器, TIM4由MSP_TIM_Init()配置). 由Hardware_Init()调用.
 *******************************************************************************************************************/
extern void MSP_MONITOR_Init(void);

/*******************************************************************************************************************
 * @brief      MSP_MONITOR_Process
 * @attention  在main while循环中直接调用. 内部通过相邻调用的时间差测量循环周期.
 *             每MSP_MONITOR_REPORT_COUNT次采样输出: 平均延时/最大延时/延时率/阻塞次数.
 *******************************************************************************************************************/
extern void MSP_MONITOR_Process(void);

#else
#define MSP_MONITOR_Init()     ((void)0)
#define MSP_MONITOR_Process()  ((void)0)
#endif
#endif
