/************************************** (C) Copyright 2022-2026 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            PS_RBK_RegRegister.c
 * @brief           Roborock 协议命令映射与数据投影
 * @details         优先映射 DataCenter；无对应项先置零并预留后续实现接口.
 * @author          zhuyongjun@depower.com.cn
 * @version         V1.00
 * @date            2026-05-13
 * @copyright       DE.POWER
 * *****************************************************************************************************************/

#include "PS_RBK.h"

#ifdef PS_USED_PROTOCOL_RBK

#include "data_center.h"
#include <string.h>

tPS_RBK_DeviceInfo_t gPS_RBK_DeviceInfo;
tPS_RBK_DynamicInfo_t gPS_RBK_DynamicInfo;

uint8_t gPS_RBK_FanEnCmd = 0;
uint8_t gPS_RBK_Led41Buf[48];
uint8_t gPS_RBK_Led41Len = 0;
uint8_t gPS_RBK_Led42Buf[48];
uint8_t gPS_RBK_Led42Len = 0;
uint8_t gPS_RBK_Led43Buf[48];
uint8_t gPS_RBK_Led43Len = 0;

/**
 * @brief   将32位容量钳位到16位输出.
 */
static uint16_t PS_RBK_ClampU32ToU16(uint32_t value)
{
    return (value > 0xFFFFu) ? 0xFFFFu : (uint16_t)value;
}

/**
 * @brief   构建设备信息响应(命令0x01).
 * @note    版本字段当前按 DataCenter 直接映射，后续可按客户编码规则重构.
 */
static void PS_RBK_Hook_PrepareDeviceInfo(void)
{
    memset(&gPS_RBK_DeviceInfo, 0, sizeof(gPS_RBK_DeviceInfo));
    gPS_RBK_DeviceInfo.ret = 0;

    memcpy(gPS_RBK_DeviceInfo.product_id, gDataCenter.Version.sn, sizeof(gPS_RBK_DeviceInfo.product_id));
    memcpy(gPS_RBK_DeviceInfo.factory, gDataCenter.Version.mfg_code, sizeof(gPS_RBK_DeviceInfo.factory));
    memcpy(gPS_RBK_DeviceInfo.product_model, gDataCenter.Version.prod_model, sizeof(gPS_RBK_DeviceInfo.product_model));

    gPS_RBK_DeviceInfo.app_crc = (uint16_t)(gDataCenter.Version.app_crc & 0xFFFFu);
}

/**
 * @brief   构建动态信息响应(命令0x11).
 * @note    按V2.8要求，充电器电压暂固定为0(整机屏蔽).
 */
static void PS_RBK_Hook_PrepareDynamicInfo(void)
{
    uint8_t i;

    memset(&gPS_RBK_DynamicInfo, 0, sizeof(gPS_RBK_DynamicInfo));
    gPS_RBK_DynamicInfo.report_type = 0;

    for (i = 0; i < 7; i++)
    {
        gPS_RBK_DynamicInfo.cell_volt[i] = gDataCenter.Sample.cell_volt[i];
    }

    gPS_RBK_DynamicInfo.curr = gDataCenter.Sample.current;
    gPS_RBK_DynamicInfo.temp[0] = gDataCenter.FeatTemp.t_avg;
    gPS_RBK_DynamicInfo.temp[1] = gDataCenter.FeatTemp.t_mos;
    gPS_RBK_DynamicInfo.charger_volt = 0;
    gPS_RBK_DynamicInfo.soc = gDataCenter.FeatSOC.soc;
    gPS_RBK_DynamicInfo.cap = PS_RBK_ClampU32ToU16(gDataCenter.FeatSOC.cap_rm);
    gPS_RBK_DynamicInfo.sys_sta = gDataCenter.FeatTotal.sys_stat;
    gPS_RBK_DynamicInfo.ext_sig = gDataCenter.FeatTotal.in_stat;
    gPS_RBK_DynamicInfo.mos_sta = gDataCenter.FeatTotal.out_stat;
    gPS_RBK_DynamicInfo.except_flag[0] = gDataCenter.FeatDiag.flt;
    gPS_RBK_DynamicInfo.except_flag[1] = gDataCenter.FeatDiag.wrn;
}

/**
 * @brief   风机EN写后预留回调.
 */
static void PS_RBK_Hook_FanEnAfterWrite(void)
{
    /* 预留: 后续映射风机EN硬件控制逻辑 */
}

/**
 * @brief   灯板0x41命令写后预留回调.
 */
static void PS_RBK_Hook_Led41AfterWrite(void)
{
    /* 预留: 后续接入灯板驱动执行流程 */
}

/**
 * @brief   灯板0x42命令写后预留回调.
 */
static void PS_RBK_Hook_Led42AfterWrite(void)
{
    /* 预留: 后续接入灯板驱动执行流程 */
}

/**
 * @brief   灯板0x43命令写后预留回调.
 */
static void PS_RBK_Hook_Led43AfterWrite(void)
{
    /* 预留: 后续接入灯板驱动执行流程 */
}

const tPS_RBK_CmdReg_t gPS_RBK_CmdRegList[] =
{
    {0x01, PS_RBK_CMD_ReadOnly,  (uint8_t*)&gPS_RBK_DeviceInfo,  (uint8_t)sizeof(gPS_RBK_DeviceInfo),  true,  NULL, NULL, PS_RBK_Hook_PrepareDeviceInfo, NULL},
    {0x11, PS_RBK_CMD_ReadOnly,  (uint8_t*)&gPS_RBK_DynamicInfo, (uint8_t)sizeof(gPS_RBK_DynamicInfo), true,  NULL, NULL, PS_RBK_Hook_PrepareDynamicInfo, NULL},
    {0x22, PS_RBK_CMD_ReadWrite, (uint8_t*)&gPS_RBK_FanEnCmd,    (uint8_t)sizeof(gPS_RBK_FanEnCmd),    true,  NULL, PS_RBK_Hook_FanEnAfterWrite, NULL, NULL},
    {0x41, PS_RBK_CMD_ReadWrite, (uint8_t*)gPS_RBK_Led41Buf,     (uint8_t)sizeof(gPS_RBK_Led41Buf),    true,  NULL, PS_RBK_Hook_Led41AfterWrite, NULL, NULL},
    {0x42, PS_RBK_CMD_ReadWrite, (uint8_t*)gPS_RBK_Led42Buf,     (uint8_t)sizeof(gPS_RBK_Led42Buf),    true,  NULL, PS_RBK_Hook_Led42AfterWrite, NULL, NULL},
    {0x43, PS_RBK_CMD_ReadWrite, (uint8_t*)gPS_RBK_Led43Buf,     (uint8_t)sizeof(gPS_RBK_Led43Buf),    true,  NULL, PS_RBK_Hook_Led43AfterWrite, NULL, NULL},
    {0x00, PS_RBK_CMD_Disabled,  NULL,                            0,                                      false, NULL, NULL, NULL, NULL},
};

#endif
