/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            SSP_DEF.h
 * @brief           None.
 * @details         no details
 * @attention       no attention
 * @author          zhuyongjun@depower.com.cn
 * @version         V2.00
 * @date            2024-02-23
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
#ifndef __SSP_DEF__
#define __SSP_DEF__

// <<< Use Configuration Wizard in Context Menu >>>

// <h>************************    CommSI2CWukong    ************************
// <c1>Using WUKONGSI2C Module
// <i>是否使用WUKONGI2C模块
//#define SSP_USED_MODULE_WUKONGSI2C
// </c>
// </h>


// <h>************************    TFT DRAW    ************************
// <c1>Using TFT Draw Module
// <i>是否使用TFT绘制服务模块
//#define SSP_USED_MODULE_TFT_DRAW
// </c>

// <c1>Run TFT Draw Demo
// <i>是否运行TFT绘制演示
//#define SSP_TFT_DRAW_TEST_ENABLE
// </c>

// <o>TFT Draw Process Period(ms)<1-1000>
// <i>TFT绘制服务Process调用周期
#define SSP_TFT_DRAW_PROCESS_PERIOD_MS 50
// </h>

/**
 * @brief   Enable the unified FlashZone partition and LoopLite storage module.
 * @note    Runtime write tests are not enabled in the production application.
 */
//#define SSP_USED_MODULE_FLASHZONE
#define SSP_FLASHZONE_PAYLOAD_MAX       32

// <h>************************    DR19 BMS    ************************
// <c1>启用 DR19 EIS 服务：负责调度 BQ7982X 的阻抗采样、计算与结果上报
#define SSP_USED_MODULE_EIS
// </c>

// <c1>启用 BQ7982X 后台监控服务：周期采集电芯、电流、温度及故障状态
#define SSP_USED_MODULE_BQ7982X_MONITOR
// </c>

// <c1>启用软件保护服务：使用 BQ 监控数据计算保护条件并控制 MOS
#define SSP_USED_MODULE_PROTECT
// </c>
// </h>


// <h>************************    Diagnose    ************************
// <c1>Using Diagnose Module
// <i>是否使用Diagnose模块
//#define SSP_USED_MODULE_DIAGNOSE
// </c>

// <c1>Print Diagnose Infomation
// <i>是否使用Diagnose名字字符串打印
//#define SSP_USED_DIAGNOSE_Print
// </c>

// </h>

// <<< end of configuration section >>>

#endif
