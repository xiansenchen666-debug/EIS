/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            MSP_MONITOR.c
 * @brief           系统监控模块 — 主循环阻塞检测 (裸机版, N32L406)
 * @details         时间源: 复用MSP_TIM模块的TIM4自由运行计数器 (PSC=SystemCoreClock/1MHz-1, ARR=0xFFFF)
 *                  TIM4由MSP_TIM_Init()初始化, 本模块不再独立初始化定时器
 *                  读取TIM4->CNT获取1us分辨率时间戳, Delta天然处理16位回绕
 *                  Process内部用gTickMs做10ms节流, 每10ms采样一次
 *                  采样满MSP_MONITOR_REPORT_COUNT次后输出统计报告
 *
 *                  使用方法 (main.c中仅需一行):
 *                    while (1) {
 *                        SoftTimer_Polling(...);
 *                        MSP_MONITOR_Process();
 *                    }
 * @author          zhuyongjun@depower.com.cn
 * @version         V6.00
 * @date            2025-05-09
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#include "MSP_INIT_LIST.h"
#include "MSP_MONITOR.h"
#include "ProjectConfig.h"
#include "n32l40x_tim.h"

#define DBG_SECTION_NAME "MON"
#define DBG_LEVEL        DBG_LOG
#include <rtdbg.h>

const uint8_t gMspMonitor_Ver = (6);

#ifdef MSP_USED_MODULE_MONITOR

/* ==================================================================================================================
 * 时间源: 复用MSP_TIM模块的TIM4自由运行计数器
 * TIM4由MSP_TIM_Init()配置: PSC=SystemCoreClock/1MHz-1, ARR=0xFFFF, 1us/tick
 * 本模块无需独立初始化定时器, 仅需在Init中记录初始CNT值
 * ================================================================================================================== */

/* ==================================================================================================================
 * 内部状态
 * ================================================================================================================== */

static uint16_t s_last_cnt;            /**< @brief 上次采样时的TIM4->CNT */
static uint32_t s_last_tick;           /**< @brief 上次采样时的gTickMs */
static uint32_t s_sample_count;        /**< @brief 当前窗口已采样次数 */
static uint32_t s_window_busy_us;      /**< @brief 窗口内主循环累计耗时 (us) */

tMonitorStats gMonitorStats;

/* ==================================================================================================================
 * 公开API
 * ================================================================================================================== */

void MSP_MONITOR_Init(void)
{
    /* TIM4已由MSP_TIM_Init()初始化, 此处仅记录初始CNT */
    s_last_cnt  = TIM4->CNT;
    s_last_tick = gTickMs;
}

void MSP_MONITOR_Process(void)
{
    /* ---- 10ms节流: 未到采样时刻直接返回 ---- */
    uint32_t now_tick = gTickMs;
    if (now_tick - s_last_tick < 10)
        return;
    s_last_tick = now_tick;

    /* ---- 读取TIM4->CNT, 计算delta ---- */
    uint16_t now_cnt   = TIM4->CNT;
    uint16_t delta_cnt = (uint16_t)(now_cnt - s_last_cnt);
    s_last_cnt = now_cnt;

    if (delta_cnt == 0)
        return;

    uint32_t delta_us = delta_cnt;

    /* ---- 统计更新 ---- */
    s_sample_count++;
    s_window_busy_us += delta_us;

    if (delta_us > gMonitorStats.max_loop_us)
        gMonitorStats.max_loop_us = delta_us;

    if (delta_us > gMonitorStats.max_loop_us_all)
        gMonitorStats.max_loop_us_all = delta_us;

    if (delta_us >= MSP_MONITOR_BLOCK_THRESHOLD_US)
        gMonitorStats.block_count++;

    /* ---- 采样未满, 返回 ---- */
    if (s_sample_count < MSP_MONITOR_REPORT_COUNT)
        return;

    /* ---- 计算并输出报告 ---- */
    uint32_t avg_us = s_window_busy_us / s_sample_count;
    /* 阻塞率 = 阻塞次数 / 总采样次数, x10表示(0~1000 = 0.0%~100.0%) */
    uint32_t blk_rate_x10 = gMonitorStats.block_count * 1000u / s_sample_count;

    LOG_I("Avg:%uus Max:%uus BlkRate:%u.%u%% Blk:%u",
        (unsigned)avg_us,
        (unsigned)gMonitorStats.max_loop_us,
        (unsigned)(blk_rate_x10 / 10),
        (unsigned)(blk_rate_x10 % 10),
        (unsigned)gMonitorStats.block_count);

    /* 重置窗口统计 (全局量不清零) */
    s_sample_count    = 0;
    s_window_busy_us  = 0;
    gMonitorStats.max_loop_us  = 0;
    gMonitorStats.block_count  = 0;
}

#endif /* MSP_USED_MODULE_MONITOR */
