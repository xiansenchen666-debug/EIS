#include "SOC_Target.h"

#include "SOC.h"
#include "SOC_Para.h"
#include "SSP_DR19_CONFIG.h"
#include "SSP_EIS.h"
#include "data_center.h"

#include <limits.h>
#include <string.h>

#define SOC_TARGET_WAKE_VALID_TICKS       150U
#define SOC_TARGET_100MS_SLOT_COUNT       10U
#define SOC_TARGET_1S_SLOT_COUNT          100U
#define SOC_TARGET_FCC_SLOT               40U
#define SOC_TARGET_SOH_SLOT               50U
#define SOC_TARGET_STORE_SLOT             80U

/* Effective PRO default EVE-cell end conditions (13S4P). */
#define SOC_TARGET_FULL_CELL_MV            4150
#define SOC_TARGET_FULL_MIN_CELL_MV        3600
#define SOC_TARGET_FULL_AVG_CELL_MV        4000
#define SOC_TARGET_FULL_END_CURRENT_MA     280
#define SOC_TARGET_EMPTY_CELL_MV           (DR19_SW_UV_SET_MV + 10)
#define SOC_TARGET_EMPTY_AVG_CELL_MV       3025
#define SOC_TARGET_DIRECTION_CURRENT_MA    100
#define SOC_TARGET_END_DEBOUNCE_S          10U
#define SOC_TARGET_END_FLAG_HOLD_S         20U

typedef struct
{
    uint16_t wake_valid_ticks;
    uint8_t task_100ms_slot;
    uint8_t task_1s_slot;
    uint8_t relax_tick;
    uint8_t ready;
    uint8_t full_charge_flag;
    uint8_t full_discharge_flag;
    uint8_t full_charge_armed;
    uint8_t full_discharge_armed;
    uint8_t full_charge_count_s;
    uint8_t full_discharge_count_s;
    uint8_t full_charge_hold_s;
    uint8_t full_discharge_hold_s;
    uint32_t relax_time_s;
} tSOC_TargetState_t;

static tSOC_TargetState_t sSocTarget;

static int32_t SOC_Target_AbsCurrent(int32_t current_ma)
{
    if (current_ma == INT32_MIN)
    {
        return INT32_MAX;
    }
    return (current_ma < 0) ? -current_ma : current_ma;
}

bool SOC_Target_AreSamplesReady(void)
{
    if (!SSP_EIS_IsBqReady() || SSP_EIS_IsMeasuringExclusive() ||
        (SSP_EIS_GetCellCount() != DR19_CELL_COUNT))
    {
        return false;
    }
    if (!DataCenter_IsCellSampleFresh() ||
        !DataCenter_IsCurrentSampleFreshValid() ||
        !DataCenter_IsNtc1SampleFreshValid())
    {
        return false;
    }
    if ((gDataCenter.FeatVolt.volt_min <= 2000) ||
        (gDataCenter.FeatVolt.volt_max >= 4500) ||
        (gDataCenter.FeatVolt.volt_min > gDataCenter.FeatVolt.volt_max))
    {
        return false;
    }
    if ((gDataCenter.FeatTemp.t_min <= -40) ||
        (gDataCenter.FeatTemp.t_min >= 100))
    {
        return false;
    }
    return true;
}

static void SOC_Target_UpdateRelaxTime(bool samples_ready)
{
    int32_t current_limit_ma;
    int32_t current_ma;

    current_limit_ma = (int32_t)constantPara.DEF_CELLSMALLCURRENT_LIMIT *
        (int32_t)constantPara.DEF_CELL_NUM_PARALLEL;
    current_ma = SOC_Interface_GetChargePositiveCurrentMa();
    if (samples_ready &&
        (SOC_Target_AbsCurrent(current_ma) <= current_limit_ma))
    {
        if (sSocTarget.relax_time_s < UINT32_MAX)
        {
            sSocTarget.relax_time_s++;
        }
    }
    else
    {
        sSocTarget.relax_time_s = 0U;
    }
}

static void SOC_Target_UpdateEndFlags(bool samples_ready)
{
    int32_t current_ma;
    bool ov_active;
    bool uv_active;
    bool full_candidate;
    bool empty_candidate;

    if (sSocTarget.full_charge_hold_s > 0U)
    {
        sSocTarget.full_charge_hold_s--;
        if (sSocTarget.full_charge_hold_s == 0U)
        {
            sSocTarget.full_charge_flag = 0U;
        }
    }
    if (sSocTarget.full_discharge_hold_s > 0U)
    {
        sSocTarget.full_discharge_hold_s--;
        if (sSocTarget.full_discharge_hold_s == 0U)
        {
            sSocTarget.full_discharge_flag = 0U;
        }
    }

    if (!samples_ready)
    {
        sSocTarget.full_charge_count_s = 0U;
        sSocTarget.full_discharge_count_s = 0U;
        gDataCenter.SoxIn.Vxx_FullBat_Flg = sSocTarget.full_charge_flag;
        gDataCenter.SoxIn.Vxx_EmptyBat_Flg = sSocTarget.full_discharge_flag;
        return;
    }

    current_ma = SOC_Interface_GetChargePositiveCurrentMa();
    ov_active =
        (gDataCenter.FeatDiag.prt_A &
         (uint16_t)(1U << DR19_PROTECT_BIT_CELL_OV)) != 0U;
    uv_active =
        (gDataCenter.FeatDiag.prt_A &
         (uint16_t)(1U << DR19_PROTECT_BIT_CELL_UV)) != 0U;

    if ((gDataCenter.FeatVolt.volt_max <= DR19_SW_OV_RELEASE_MV) ||
        (current_ma <= -SOC_TARGET_DIRECTION_CURRENT_MA))
    {
        sSocTarget.full_charge_armed = 1U;
    }
    if ((gDataCenter.FeatVolt.volt_min >= DR19_SW_UV_RELEASE_MV) ||
        (current_ma >= SOC_TARGET_DIRECTION_CURRENT_MA))
    {
        sSocTarget.full_discharge_armed = 1U;
    }

    full_candidate =
        (current_ma >= 0) &&
        (gDataCenter.FeatVolt.volt_min >= SOC_TARGET_FULL_MIN_CELL_MV) &&
        (gDataCenter.FeatVolt.v_avg >= SOC_TARGET_FULL_AVG_CELL_MV) &&
        (ov_active ||
         ((gDataCenter.FeatVolt.volt_max >= SOC_TARGET_FULL_CELL_MV) &&
          (current_ma >= SOC_TARGET_DIRECTION_CURRENT_MA) &&
          (current_ma <= SOC_TARGET_FULL_END_CURRENT_MA)));
    empty_candidate =
        (current_ma <= 0) &&
        (gDataCenter.FeatVolt.volt_max < DEF_CELL_VH_THR) &&
        (uv_active ||
         (gDataCenter.FeatVolt.volt_min <= SOC_TARGET_EMPTY_CELL_MV) ||
         (gDataCenter.FeatVolt.v_avg <= SOC_TARGET_EMPTY_AVG_CELL_MV));

    if ((sSocTarget.full_charge_armed != 0U) && full_candidate)
    {
        if (sSocTarget.full_charge_count_s < SOC_TARGET_END_DEBOUNCE_S)
        {
            sSocTarget.full_charge_count_s++;
        }
        if (sSocTarget.full_charge_count_s >= SOC_TARGET_END_DEBOUNCE_S)
        {
            sSocTarget.full_charge_flag = 1U;
            sSocTarget.full_charge_hold_s = SOC_TARGET_END_FLAG_HOLD_S;
            sSocTarget.full_charge_armed = 0U;
            sSocTarget.full_charge_count_s = 0U;
            sSocTarget.full_discharge_flag = 0U;
            sSocTarget.full_discharge_hold_s = 0U;
        }
    }
    else
    {
        sSocTarget.full_charge_count_s = 0U;
    }

    if ((sSocTarget.full_discharge_armed != 0U) && empty_candidate)
    {
        if (sSocTarget.full_discharge_count_s < SOC_TARGET_END_DEBOUNCE_S)
        {
            sSocTarget.full_discharge_count_s++;
        }
        if (sSocTarget.full_discharge_count_s >= SOC_TARGET_END_DEBOUNCE_S)
        {
            sSocTarget.full_discharge_flag = 1U;
            sSocTarget.full_discharge_hold_s = SOC_TARGET_END_FLAG_HOLD_S;
            sSocTarget.full_discharge_armed = 0U;
            sSocTarget.full_discharge_count_s = 0U;
            sSocTarget.full_charge_flag = 0U;
            sSocTarget.full_charge_hold_s = 0U;
        }
    }
    else
    {
        sSocTarget.full_discharge_count_s = 0U;
    }

    gDataCenter.SoxIn.Vxx_FullBat_Flg = sSocTarget.full_charge_flag;
    gDataCenter.SoxIn.Vxx_EmptyBat_Flg = sSocTarget.full_discharge_flag;
}

static void SOC_Target_Run100msSlot(void)
{
    switch (sSocTarget.task_100ms_slot)
    {
        case 0U:
            Fcn_HisCapCalcTask_100ms_1();
            break;
        case 1U:
            Fcn_BSOCCalcTask_100ms_2();
            break;
        case 2U:
            Fcn_TSOCCalcTask_100ms_3();
            break;
        case 3U:
            Fcn_TSOCDispCalcTask_100ms_4();
            break;
        case 4U:
            Fcn_EDVCorrectionTask_100ms_5();
            break;
        case 5U:
            Fcn_CycNumCalcTask_100ms_6();
            break;
        default:
            break;
    }

    sSocTarget.task_100ms_slot++;
    if (sSocTarget.task_100ms_slot >= SOC_TARGET_100MS_SLOT_COUNT)
    {
        sSocTarget.task_100ms_slot = 0U;
    }
}

static void SOC_Target_Run1sSlot(void)
{
    if (sSocTarget.task_1s_slot == SOC_TARGET_FCC_SLOT)
    {
        Fcn_FCCCalcTask_1s_3();
    }
    else if (sSocTarget.task_1s_slot == SOC_TARGET_SOH_SLOT)
    {
        Fcn_SOHCalcTask_1s_4();
    }
    else if (sSocTarget.task_1s_slot == SOC_TARGET_STORE_SLOT)
    {
        Fcn_DataStoreNVMTask_1s_7();
    }

    sSocTarget.task_1s_slot++;
    if (sSocTarget.task_1s_slot >= SOC_TARGET_1S_SLOT_COUNT)
    {
        sSocTarget.task_1s_slot = 0U;
    }
}

void SOC_Target_Init(void)
{
    (void)memset(&sSocTarget, 0, sizeof(sSocTarget));
    sSocTarget.full_charge_armed = 1U;
    sSocTarget.full_discharge_armed = 1U;
    gDataCenter.SoxIn.Vxx_FullBat_Flg = 0U;
    gDataCenter.SoxIn.Vxx_EmptyBat_Flg = 0U;
    SOC_Interface_Reset();
    SOC_initialize();
    SOC_Interface_RefreshInputs(0U, 0U);
    SOC_Interface_PublishOutputs();
}

void SOC_Target_Task10ms(void)
{
    bool samples_ready;

    samples_ready = SOC_Target_AreSamplesReady();
    sSocTarget.relax_tick++;
    if (sSocTarget.relax_tick >= SOC_TARGET_1S_SLOT_COUNT)
    {
        sSocTarget.relax_tick = 0U;
        SOC_Target_UpdateRelaxTime(samples_ready);
        SOC_Target_UpdateEndFlags(samples_ready);
    }

    SOC_Interface_RefreshInputs(samples_ready ? 1U : 0U,
                                sSocTarget.relax_time_s);

    if (sSocTarget.ready == 0U)
    {
        if (samples_ready)
        {
            if (sSocTarget.wake_valid_ticks < SOC_TARGET_WAKE_VALID_TICKS)
            {
                sSocTarget.wake_valid_ticks++;
            }
            if (sSocTarget.wake_valid_ticks >= SOC_TARGET_WAKE_VALID_TICKS)
            {
                Fcn_SOCInitTask_WkUp();
                sSocTarget.ready = 1U;
                sSocTarget.task_100ms_slot = 0U;
                sSocTarget.task_1s_slot = 0U;
            }
        }
        else
        {
            sSocTarget.wake_valid_ticks = 0U;
        }

        SOC_Interface_PublishOutputs();
        return;
    }

    if (!samples_ready)
    {
        SOC_Interface_PublishOutputs();
        return;
    }

    Fcn_BSOC_IntgTask_10ms();
    SOC_Target_Run100msSlot();
    SOC_Target_Run1sSlot();
    SOC_Interface_PublishOutputs();
}

bool SOC_Target_IsReady(void)
{
    return (sSocTarget.ready != 0U);
}

uint32_t SOC_Target_GetRelaxTimeSeconds(void)
{
    return sSocTarget.relax_time_s;
}

void SOC_Target_SetFullFlags(bool full_charge, bool full_discharge)
{
    if (full_charge && full_discharge)
    {
        full_charge = false;
        full_discharge = false;
    }
    sSocTarget.full_charge_flag = full_charge ? 1U : 0U;
    sSocTarget.full_discharge_flag = full_discharge ? 1U : 0U;
    sSocTarget.full_charge_hold_s =
        full_charge ? SOC_TARGET_END_FLAG_HOLD_S : 0U;
    sSocTarget.full_discharge_hold_s =
        full_discharge ? SOC_TARGET_END_FLAG_HOLD_S : 0U;
    sSocTarget.full_charge_armed = full_charge ? 0U : 1U;
    sSocTarget.full_discharge_armed = full_discharge ? 0U : 1U;
    gDataCenter.SoxIn.Vxx_FullBat_Flg = sSocTarget.full_charge_flag;
    gDataCenter.SoxIn.Vxx_EmptyBat_Flg = sSocTarget.full_discharge_flag;
}

bool SOC_Target_LoadNvm(const tSOC_NvmData_t *data, bool valid)
{
    if (sSocTarget.ready != 0U)
    {
        return false;
    }
    SOC_Interface_LoadNvm(data, valid ? 1U : 0U);
    return true;
}

void SOC_Target_ExportNvm(tSOC_NvmData_t *data)
{
    SOC_Interface_ExportNvm(data);
}

bool SOC_Target_IsNvmSaveRequested(void)
{
    return (SOC_Interface_IsNvmSavePending() != 0U);
}

void SOC_Target_AcknowledgeNvmSaved(void)
{
    SOC_Interface_AcknowledgeNvmSave();
}
