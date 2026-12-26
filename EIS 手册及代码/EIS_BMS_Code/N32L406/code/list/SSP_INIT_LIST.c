/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            SSP_INIT_LIST.c
 * @brief           None.
 * @details         no details
 * @attention       no attention
 * @author          zhuyongjun@depower.com.cn
 * @version         V2.00
 * @date            2024-02-23
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
#include "SSP_INIT_LIST.h"
#include "BSP_DEF.h"
#include "MSP_FLASH.h"
#include "PS_CUD.h"
#include "SSP_DR19_CONFIG.h"
#include "SSP_EIS.h"
#include "SSP_PROTECT.h"
#include "SSP_BALANCE.h"
#include "SSP_LITHIUM_PLATING_SERVICE.h"
#include "data_center.h"
#include "main.h"
#ifdef BSP_USED_MODULE_NORFLASH
#include "BSP_NORFLASH.h"
#endif

#ifdef PS_USED_PROTOCOL_CUD
extern uint32_t gPS_CUD_UptimeSeconds;

/*
 * DR19 CUD 集中寄存器表
 * ====================
 * 与参考工程的 SSP_INIT_LIST 表驱动方式一致：所有上位机可见数据都只在
 * 本表登记。0xB0 写入的命令先保存到变量，由周期任务识别和执行；读取
 * 0x70 只读取硬件版本，0x71 只读取软件版本；0xB2~0xBA 得到状态、
 * 监控、EIS 结果、诊断和保护参数，不再主动发送 ASCII 行。
 */
const tPS_CUD_RegRegister_t gPS_CUD_RegRegister[] =
{
    /* 通用 BMS 数据中心。 */
    {0x60, PS_CUD_COMM_ReadOnly,  (uint8_t *)&gDataCenter.Time,      sizeof(gDataCenter.Time)},
    {0x70, PS_CUD_COMM_ReadOnly,  (uint8_t *)gEIS_HardwareVersion,   sizeof(gEIS_HardwareVersion)},
    {0x71, PS_CUD_COMM_ReadOnly,  (uint8_t *)gEIS_SoftwareVersion,   sizeof(gEIS_SoftwareVersion)},
    {0x80, PS_CUD_COMM_ReadOnly,  (uint8_t *)&gDataCenter.Sample,    sizeof(gDataCenter.Sample)},
    {0x90, PS_CUD_COMM_ReadOnly,  (uint8_t *)&gDataCenter.FeatTotal, sizeof(gDataCenter.FeatTotal)},
    {0x91, PS_CUD_COMM_ReadOnly,  (uint8_t *)&gDataCenter.FeatVolt,  sizeof(gDataCenter.FeatVolt)},
    {0x92, PS_CUD_COMM_ReadOnly,  (uint8_t *)&gDataCenter.FeatCurr,  sizeof(gDataCenter.FeatCurr)},
    {0x93, PS_CUD_COMM_ReadOnly,  (uint8_t *)&gDataCenter.FeatTemp,  sizeof(gDataCenter.FeatTemp)},
    {0x94, PS_CUD_COMM_ReadOnly,  (uint8_t *)&gDataCenter.FeatSOC,   sizeof(gDataCenter.FeatSOC)},
    {0x95, PS_CUD_COMM_ReadOnly,  (uint8_t *)&gDataCenter.FeatDiag,  sizeof(gDataCenter.FeatDiag)},
    {0x96, PS_CUD_COMM_ReadOnly,  (uint8_t *)&gDataCenter.FeatStat,  sizeof(gDataCenter.FeatStat)},
    {0xA1, PS_CUD_COMM_ReadOnly,  (uint8_t *)&gDataCenter.SoxIn,     sizeof(gDataCenter.SoxIn)},
    {0xA2, PS_CUD_COMM_ReadOnly,  (uint8_t *)&gDataCenter.SoxOut,    sizeof(gDataCenter.SoxOut)},
    {0xA3, PS_CUD_COMM_ReadOnly,  (uint8_t *)&gDataCenter.SoxMid,    sizeof(gDataCenter.SoxMid)},
    {0xA4, PS_CUD_COMM_ReadOnly,  (uint8_t *)&gDataCenter.SoxInit,   sizeof(gDataCenter.SoxInit)},
    {0xA5, PS_CUD_COMM_ReadOnly,  (uint8_t *)&gDataCenter.SoxStore,  sizeof(gDataCenter.SoxStore)},

    /* EIS CUD 控制和结果区。 */
    {0xB0, PS_CUD_COMM_ReadWrite, (uint8_t *)&gSSP_EIS_CudCommand,       sizeof(gSSP_EIS_CudCommand)},
    {0xB1, PS_CUD_COMM_ReadWrite, (uint8_t *)&gSSP_EIS_CudConfig,        sizeof(gSSP_EIS_CudConfig)},
    {0xB2, PS_CUD_COMM_ReadOnly,  (uint8_t *)&gSSP_EIS_CudStatus,        sizeof(gSSP_EIS_CudStatus)},
    {0xB3, PS_CUD_COMM_ReadOnly,  (uint8_t *)&gSSP_EIS_CudMonitor,       sizeof(gSSP_EIS_CudMonitor)},
    {0xB4, PS_CUD_COMM_ReadOnly,  (uint8_t *)&gSSP_EIS_CudImpedance,     sizeof(gSSP_EIS_CudImpedance)},
    {0xB5, PS_CUD_COMM_ReadOnly,  (uint8_t *)&gSSP_EIS_CudExcitation,    sizeof(gSSP_EIS_CudExcitation)},
    {0xB6, PS_CUD_COMM_ReadWrite, (uint8_t *)&gSSP_EIS_CudSweepSelector, sizeof(gSSP_EIS_CudSweepSelector)},
    {0xB7, PS_CUD_COMM_ReadOnly,  (uint8_t *)&gSSP_EIS_CudSweepWindow,   sizeof(gSSP_EIS_CudSweepWindow)},
    {0xB8, PS_CUD_COMM_ReadOnly,  (uint8_t *)&gSSP_EIS_CudDiagnostic,    sizeof(gSSP_EIS_CudDiagnostic)},
    {0xB9, PS_CUD_COMM_ReadWrite, (uint8_t *)&gSSP_PROTECT_CudConfig,    sizeof(gSSP_PROTECT_CudConfig)},
    {0xC1, PS_CUD_COMM_ReadOnly, (uint8_t *)&gSSP_EIS_CellDisplay, sizeof(gSSP_EIS_CellDisplay)},
    {0xBA, PS_CUD_COMM_ReadOnly, (uint8_t *)&gSSP_BALANCE_Diagnostic, sizeof(gSSP_BALANCE_Diagnostic)},
    {0xBB, PS_CUD_COMM_ReadOnly, (uint8_t *)&gLP_CudSummary, sizeof(gLP_CudSummary)},
    {0xBE, PS_CUD_COMM_ReadWrite, (uint8_t *)&gLP_ReplayRequest, sizeof(gLP_ReplayRequest)},
    {0xBF, PS_CUD_COMM_ReadOnly, (uint8_t *)&gLP_ReplayAck, sizeof(gLP_ReplayAck)},
    {0xD0, PS_CUD_COMM_ReadOnly, (uint8_t *)&gLP_CudDetails[0], sizeof(LP_CudDetail)},
    {0xD1, PS_CUD_COMM_ReadOnly, (uint8_t *)&gLP_CudDetails[1], sizeof(LP_CudDetail)},
    {0xD2, PS_CUD_COMM_ReadOnly, (uint8_t *)&gLP_CudDetails[2], sizeof(LP_CudDetail)},
    {0xD3, PS_CUD_COMM_ReadOnly, (uint8_t *)&gLP_CudDetails[3], sizeof(LP_CudDetail)},
    {0xD4, PS_CUD_COMM_ReadOnly, (uint8_t *)&gLP_CudDetails[4], sizeof(LP_CudDetail)},
    {0xD5, PS_CUD_COMM_ReadOnly, (uint8_t *)&gLP_CudDetails[5], sizeof(LP_CudDetail)},
    {0xD6, PS_CUD_COMM_ReadOnly, (uint8_t *)&gLP_CudDetails[6], sizeof(LP_CudDetail)},
    {0xD7, PS_CUD_COMM_ReadOnly, (uint8_t *)&gLP_CudDetails[7], sizeof(LP_CudDetail)},
    {0xD8, PS_CUD_COMM_ReadOnly, (uint8_t *)&gLP_CudDetails[8], sizeof(LP_CudDetail)},
    {0xD9, PS_CUD_COMM_ReadOnly, (uint8_t *)&gLP_CudDetails[9], sizeof(LP_CudDetail)},
    {0xDA, PS_CUD_COMM_ReadOnly, (uint8_t *)&gLP_CudDetails[10], sizeof(LP_CudDetail)},
    {0xDB, PS_CUD_COMM_ReadOnly, (uint8_t *)&gLP_CudDetails[11], sizeof(LP_CudDetail)},
    {0xDC, PS_CUD_COMM_ReadOnly, (uint8_t *)&gLP_CudDetails[12], sizeof(LP_CudDetail)},
    {0xC0, PS_CUD_COMM_ReadOnly,  (uint8_t *)&gPS_CUD_UptimeSeconds,     sizeof(gPS_CUD_UptimeSeconds)},

    {0x00, PS_CUD_COMM_NULL, NULL, 0},
};

const tPS_CUD_RegHook_t gPS_CUD_RegHookRegister[] =
{
    /* 0xB0：仅排队命令，绝不在 UART 协议上下文中直接访问 BQ。 */
    {0xB0, NULL, SSP_EIS_CUD_CommandWritten, NULL, NULL},
    {0xB2, NULL, NULL, SSP_EIS_CUD_RefreshSnapshot, NULL},
    {0xB3, NULL, NULL, SSP_EIS_CUD_RefreshSnapshot, NULL},
    {0xB6, NULL, SSP_EIS_CUD_RefreshSweepWindow, NULL, NULL},
    {0xB7, NULL, NULL, SSP_EIS_CUD_RefreshSweepWindow, NULL},
    {0xB8, NULL, NULL, SSP_EIS_CUD_RefreshSnapshot, NULL},
    {0xB9, SSP_PROTECT_CudConfigWriteBegin, SSP_PROTECT_CudConfigWriteComplete, NULL, NULL},
    {0xC1, NULL, NULL, SSP_EIS_RefreshCellDisplay, NULL},
    {0xBA, NULL, NULL, SSP_BALANCE_RefreshDiagnostic, NULL},
    {0xBE, NULL, SSP_LP_ReplayWritten, NULL, NULL},
    {0x00, NULL, NULL, NULL, NULL},
};
#endif

/*
 * DR19 软件保护条件表
 * ==================
 * BQ 电压/电流先由 DataCenter 校验有效性和 freshness；只有数据可信时，
 * 下面的触发/释放条件才可能为真。阈值和延时定义在 SSP_DR19_CONFIG.h，
 * SSP_PROTECT 周期扫描本表并执行迟滞与延时锁存，SSP_MOS 最终应用许可。
 */
static bool SSP_INIT_LIST_CellOvSet(void)
{
    // 最新单体最大电压达到 OV 触发阈值。
    return DataCenter_IsCellSampleFresh() &&
           (gDataCenter.FeatVolt.volt_max >= DR19_SW_OV_SET_MV);
}

static bool SSP_INIT_LIST_CellOvRelease(void)
{
    // 最大电压回落到 OV 释放阈值，且样本仍然新鲜。
    return DataCenter_IsCellSampleFresh() &&
           (gDataCenter.FeatVolt.volt_max <= DR19_SW_OV_RELEASE_MV);
}

static bool SSP_INIT_LIST_CellOvCurrentRelease(void)
{
    // 放电电流达到 100 mA 时立即允许充电 MOS 恢复。
    return DataCenter_IsCurrentSampleFreshValid() &&
           (gSSP_PROTECT_DischargeCurrentMa >= DR19_SW_OV_CURRENT_RELEASE_MA);
}

static bool SSP_INIT_LIST_CellUvSet(void)
{
    // 最新单体最小电压低于 UV 触发阈值。
    return DataCenter_IsCellSampleFresh() &&
           (gDataCenter.FeatVolt.volt_min <= DR19_SW_UV_SET_MV);
}

static bool SSP_INIT_LIST_CellUvRelease(void)
{
    // 最小电压恢复到 UV 释放阈值，且样本仍然新鲜。
    return DataCenter_IsCellSampleFresh() &&
           (gDataCenter.FeatVolt.volt_min >= DR19_SW_UV_RELEASE_MV);
}

static bool SSP_INIT_LIST_CellUvCurrentRelease(void)
{
    // 充电电流达到 100 mA 时立即允许放电 MOS 恢复。
    return DataCenter_IsCurrentSampleFreshValid() &&
           (gSSP_PROTECT_ChargeCurrentMa >= DR19_SW_UV_CURRENT_RELEASE_MA);
}

static bool SSP_INIT_LIST_ChgOc1Set(void)
{
    // BQ CURRENT1 有效时检查一级充电过流。
    return DataCenter_IsCurrentSampleFreshValid() &&
           (gSSP_PROTECT_ChargeCurrentMa >= DR19_CHG_OC1_SET_MA);
}

static bool SSP_INIT_LIST_ChgOc1Release(void)
{
    return DataCenter_IsCurrentSampleFreshValid() &&
           (gSSP_PROTECT_AbsoluteCurrentMa <= DR19_CHG_OC1_RELEASE_MA);
}

static bool SSP_INIT_LIST_DsgOc1Set(void)
{
    return DataCenter_IsCurrentSampleFreshValid() &&
           (gSSP_PROTECT_DischargeCurrentMa >= DR19_DSG_OC1_SET_MA);
}

static bool SSP_INIT_LIST_DsgOc1Release(void)
{
    return DataCenter_IsCurrentSampleFreshValid() &&
           (gSSP_PROTECT_AbsoluteCurrentMa <= DR19_DSG_OC1_RELEASE_MA);
}

static bool SSP_INIT_LIST_DsgOc2Set(void)
{
    return DataCenter_IsCurrentSampleFreshValid() &&
           (gSSP_PROTECT_DischargeCurrentMa >= DR19_DSG_OC2_SET_MA);
}

static bool SSP_INIT_LIST_DsgOc2Release(void)
{
    return DataCenter_IsCurrentSampleFreshValid() &&
           (gSSP_PROTECT_AbsoluteCurrentMa <= DR19_DSG_OC2_RELEASE_MA);
}

static bool SSP_INIT_LIST_ChgHighTempSet(void)
{
    // 本地温度保护仅使用 NTC1 电芯温度，NTC2 用于显示。
    return ((DataCenter_GetFreshNtcMask() & 1u) != 0u) &&
           (gDataCenter.FeatTemp.t_max >= DR19_CHG_HIGH_TEMP1_SET_C);
}

static bool SSP_INIT_LIST_ChgHighTempRelease(void)
{
    return ((DataCenter_GetFreshNtcMask() & 1u) != 0u) &&
           (gDataCenter.FeatTemp.t_max <= DR19_CHG_HIGH_TEMP1_RELEASE_C);
}

static bool SSP_INIT_LIST_DsgHighTempSet(void)
{
    // 本地温度保护仅使用 NTC1 电芯温度，NTC2 用于显示。
    return ((DataCenter_GetFreshNtcMask() & 1u) != 0u) &&
           (gDataCenter.FeatTemp.t_max >= DR19_DSG_HIGH_TEMP1_SET_C);
}

static bool SSP_INIT_LIST_DsgHighTempRelease(void)
{
    return ((DataCenter_GetFreshNtcMask() & 1u) != 0u) &&
           (gDataCenter.FeatTemp.t_max <= DR19_DSG_HIGH_TEMP1_RELEASE_C);
}

static bool SSP_INIT_LIST_ChgLowTempSet(void)
{
    // NTC1 是电芯温度；NTC2 是 MOS 温度，不参与低温保护阈值比较。
    return ((DataCenter_GetFreshNtcMask() & 1u) != 0u) &&
           (gDataCenter.FeatTemp.t_min <= DR19_CHG_LOW_TEMP1_SET_C);
}

static bool SSP_INIT_LIST_ChgLowTempRelease(void)
{
    return ((DataCenter_GetFreshNtcMask() & 1u) != 0u) &&
           (gDataCenter.FeatTemp.t_min >= DR19_CHG_LOW_TEMP1_RELEASE_C);
}

static bool SSP_INIT_LIST_DsgLowTempSet(void)
{
    return ((DataCenter_GetFreshNtcMask() & 1u) != 0u) &&
           (gDataCenter.FeatTemp.t_min <= DR19_DSG_LOW_TEMP1_SET_C);
}

static bool SSP_INIT_LIST_DsgLowTempRelease(void)
{
    return ((DataCenter_GetFreshNtcMask() & 1u) != 0u) &&
           (gDataCenter.FeatTemp.t_min >= DR19_DSG_LOW_TEMP1_RELEASE_C);
}

/*******************************************************************************************************************
 * @brief      gSSP_DIAGNOSE_PL
 * @attention  保护功能定义表.
 *             保护标志仲裁机,其原理为通过以下逻辑表达式,实现复合保护机制的仲裁.
 *
 *                  if(flag == release) 
 *                      warning_flag = orfunc || (andfunc && ((ordelayfunc || (anddelayfunc && 阈值判定)) && 延时判定))
 *                  else
 *                      release_flag = orfunc || (andfunc && ((ordelayfunc || (anddelayfunc && 阈值判定)) && 延时判定))
 * @author     zhuyongjun
 *******************************************************************************************************************/
const tDiagnoseList_t gSSP_DIAGNOSE_PL[eSSP_DIAGNOSE_MAX] = 
{
    /*  
        第一行:枚举,仲裁类型,释放使能,数据源,数据源类型,   
        第二行:保护(与,或,与延时,或延时,阈值,阈值时间,触发事件,触发后调用钩子函数) 
        第三行:恢复(与,或,与延时,或延时,恢复值,恢复时间,触发事件,触发后调用钩子函数)  切换状态机时是否重新触发事件
    */
    {   // 单体过压：电压恢复需稳定 2 s，放电电流达到 100 mA 则立即恢复。
        PRT_DEF(eSSP_DIAGNOSE_CELL_OV), CT_upwards, true, (void*)&gDataCenter.FeatVolt.volt_max, DST_INT16,
        {SSP_INIT_LIST_CellOvSet, NULL, NULL, NULL, DR19_SW_OV_SET_MV, DR19_SW_OV_DELAY_MS, Event_None, NULL},
        {SSP_INIT_LIST_CellOvRelease, SSP_INIT_LIST_CellOvCurrentRelease, NULL, NULL, DR19_SW_OV_RELEASE_MV, DR19_SW_OV_RELEASE_DELAY_MS, Event_None, NULL},
        false
    },
    {   // 单体欠压：电压恢复需稳定 3 s，充电电流达到 100 mA 则立即恢复。
        PRT_DEF(eSSP_DIAGNOSE_CELL_UV), CT_under, true, (void*)&gDataCenter.FeatVolt.volt_min, DST_INT16,
        {SSP_INIT_LIST_CellUvSet, NULL, NULL, NULL, DR19_SW_UV_SET_MV, DR19_SW_UV_DELAY_MS, Event_None, NULL},
        {SSP_INIT_LIST_CellUvRelease, SSP_INIT_LIST_CellUvCurrentRelease, NULL, NULL, DR19_SW_UV_RELEASE_MV, DR19_SW_UV_RELEASE_DELAY_MS, Event_None, NULL},
        false
    },
    {   // 一级充电过流。
        PRT_DEF(eSSP_DIAGNOSE_CHG_OC1), CT_upwards, true, (void*)&gSSP_PROTECT_ChargeCurrentMa, DST_INT32,
        {SSP_INIT_LIST_ChgOc1Set, NULL, NULL, NULL, DR19_CHG_OC1_SET_MA, DR19_CHG_OC1_DELAY_MS, Event_None, NULL},
        {SSP_INIT_LIST_ChgOc1Release, NULL, NULL, NULL, DR19_CHG_OC1_RELEASE_MA, DR19_CHG_OC1_RELEASE_DELAY_MS, Event_None, NULL},
        false
    },
    {   // 一级放电过流。
        PRT_DEF(eSSP_DIAGNOSE_DSG_OC1), CT_upwards, true, (void*)&gSSP_PROTECT_DischargeCurrentMa, DST_INT32,
        {SSP_INIT_LIST_DsgOc1Set, NULL, NULL, NULL, DR19_DSG_OC1_SET_MA, DR19_DSG_OC1_DELAY_MS, Event_None, NULL},
        {SSP_INIT_LIST_DsgOc1Release, NULL, NULL, NULL, DR19_DSG_OC1_RELEASE_MA, DR19_DSG_OC1_RELEASE_DELAY_MS, Event_None, NULL},
        false
    },
    {   // 二级放电过流。
        PRT_DEF(eSSP_DIAGNOSE_DSG_OC2), CT_upwards, true, (void*)&gSSP_PROTECT_DischargeCurrentMa, DST_INT32,
        {SSP_INIT_LIST_DsgOc2Set, NULL, NULL, NULL, DR19_DSG_OC2_SET_MA, DR19_DSG_OC2_DELAY_MS, Event_None, NULL},
        {SSP_INIT_LIST_DsgOc2Release, NULL, NULL, NULL, DR19_DSG_OC2_RELEASE_MA, DR19_DSG_OC2_RELEASE_DELAY_MS, Event_None, NULL},
        false
    },
    {   // PB2 短路保护：低电平触发并关闭充、放电 MOS，高电平稳定后恢复。
        PRT_DEF(eSSP_DIAGNOSE_SHORT), CT_upwards, true, (void*)&gSSP_PROTECT_ShortActive, DST_INT32,
        {NULL, NULL, NULL, NULL, 1, DR19_SHORT_DELAY_MS, Event_None, NULL},
        {NULL, NULL, NULL, NULL, 0, DR19_SHORT_RELEASE_DELAY_MS, Event_None, NULL},
        false
    },
    {   // 充电高温。
        PRT_DEF(eSSP_DIAGNOSE_CHG_HT1), CT_upwards, true, (void*)&gDataCenter.FeatTemp.t_max, DST_INT8,
        {SSP_INIT_LIST_ChgHighTempSet, NULL, NULL, NULL, DR19_CHG_HIGH_TEMP1_SET_C, DR19_CHG_HIGH_TEMP1_DELAY_MS, Event_None, NULL},
        {SSP_INIT_LIST_ChgHighTempRelease, NULL, NULL, NULL, DR19_CHG_HIGH_TEMP1_RELEASE_C, DR19_CHG_HIGH_TEMP1_RELEASE_DELAY_MS, Event_None, NULL},
        false
    },
    {   // 充电低温：只禁止充电。
        PRT_DEF(eSSP_DIAGNOSE_CHG_LT1), CT_under, true, (void*)&gDataCenter.FeatTemp.t_min, DST_INT8,
        {SSP_INIT_LIST_ChgLowTempSet, NULL, NULL, NULL, DR19_CHG_LOW_TEMP1_SET_C, DR19_CHG_LOW_TEMP1_DELAY_MS, Event_None, NULL},
        {SSP_INIT_LIST_ChgLowTempRelease, NULL, NULL, NULL, DR19_CHG_LOW_TEMP1_RELEASE_C, DR19_CHG_LOW_TEMP1_RELEASE_DELAY_MS, Event_None, NULL},
        false
    },
    {   // 放电高温。
        PRT_DEF(eSSP_DIAGNOSE_DSG_HT1), CT_upwards, true, (void*)&gDataCenter.FeatTemp.t_max, DST_INT8,
        {SSP_INIT_LIST_DsgHighTempSet, NULL, NULL, NULL, DR19_DSG_HIGH_TEMP1_SET_C, DR19_DSG_HIGH_TEMP1_DELAY_MS, Event_None, NULL},
        {SSP_INIT_LIST_DsgHighTempRelease, NULL, NULL, NULL, DR19_DSG_HIGH_TEMP1_RELEASE_C, DR19_DSG_HIGH_TEMP1_RELEASE_DELAY_MS, Event_None, NULL},
        false
    },
    {   // PB8 硬件过温：高电平触发充电保护，低电平稳定后恢复。
        PRT_DEF(eSSP_DIAGNOSE_HW_OT2), CT_upwards, true, (void*)&gSSP_PROTECT_HardwareOverTemp2Active, DST_INT32,
        {NULL, NULL, NULL, NULL, 1, DR19_HW_OT2_SET_DELAY_MS, Event_None, NULL},
        {NULL, NULL, NULL, NULL, 0, DR19_HW_OT2_RELEASE_DELAY_MS, Event_None, NULL},
        false
    },
    {   // 放电低温：只禁止放电。
        PRT_DEF(eSSP_DIAGNOSE_DSG_LT1), CT_under, true, (void*)&gDataCenter.FeatTemp.t_min, DST_INT8,
        {SSP_INIT_LIST_DsgLowTempSet, NULL, NULL, NULL, DR19_DSG_LOW_TEMP1_SET_C, DR19_DSG_LOW_TEMP1_DELAY_MS, Event_None, NULL},
        {SSP_INIT_LIST_DsgLowTempRelease, NULL, NULL, NULL, DR19_DSG_LOW_TEMP1_RELEASE_C, DR19_DSG_LOW_TEMP1_RELEASE_DELAY_MS, Event_None, NULL},
        false
    },
};

#ifdef SSP_USED_MODULE_FLASHZONE
extern uint32_t gFlashZoneRecordOnce[3];
extern uint32_t gFlashZoneRecordHistory[3];
extern uint8_t gFlashZoneRecordSN[SSP_FLASHZONE_PAYLOAD_MAX];

/**
 * @brief      gSSP_FLASHZONE_MediumList
 * @attention  SSP FlashZone统一存储介质表, 分区表只引用介质枚举.
 * @author     Codex
 */
const tSSP_FLASHZONE_Medium_t gSSP_FLASHZONE_MediumList[eSSP_FLASHZONE_MEDIUM_MAX] =
{
    {FLASH_BASE, MSP_FLASH_TOTAL_SIZE, MSP_FLASH_PAGE_SIZE, MSP_FLASH_ZoneInit, MSP_FLASH_ZoneRead, MSP_FLASH_ZoneWrite, MSP_FLASH_ZoneErase},
#ifdef BSP_USED_MODULE_NORFLASH
    {0x00000000, BSP_NORFLASH_TOTAL_SIZE, BSP_NORFLASH_SECTOR_SIZE, BSP_NORFLASH_ZoneInit, BSP_NORFLASH_ZoneRead, BSP_NORFLASH_ZoneWrite, BSP_NORFLASH_ZoneErase},
#else
    {0x00000000, 0U, 0U, NULL, NULL, NULL, NULL},
#endif
};

/*******************************************************************************************************************
 * @brief      gSSP_FLASHZONE_PartitionList
 * @attention  SSP FlashZone统一存储分区表,上层只能通过分区枚举访问具体存储介质.
 * @author     Codex
 *******************************************************************************************************************/
const tSSP_FLASHZONE_Partition_t gSSP_FLASHZONE_PartitionList[eSSP_FLASHZONE_PARTITION_MAX] =
{
    {eSSP_FLASHZONE_MEDIUM_NORFLASH, eSSP_FLASHZONE_USAGE_LOOP,      0x00000000, BSP_NORFLASH_SECTOR_SIZE,      2U, DEF_SSP_FLASHZONE_BIND(gFlashZoneRecordSN)},
    /* Reserve the final 4 KiB of the 128 KiB device.  The old 0x0800E000
       partition overlaps the enlarged SOC-enabled application image. */
    {eSSP_FLASHZONE_MEDIUM_MCU_FLASH,  eSSP_FLASHZONE_USAGE_LOOP,    0x0801F000, MSP_FLASH_PAGE_SIZE, 2U, DEF_SSP_FLASHZONE_BIND(gFlashZoneRecordSN)},
};
#endif
