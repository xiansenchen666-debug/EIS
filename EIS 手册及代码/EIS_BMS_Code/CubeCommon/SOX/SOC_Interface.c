#include "data_center.h"
#include "SOC_Interface.h"
#include "SOC_Para.h"
#include "SSP_DR19_CONFIG.h"

#include <stdint.h>
#include <string.h>

t_SocPackGlobalInfoTypeDef tSocPackGlobalInfo;
t_SocPackInputInfoTypeDef tSocPackInputInfo;
t_SocPackOutPutInfoTypeDef tSocPackOutputInfo;

static uint8_T sNvmSavePending;

static uint16_T SOC_Interface_ClampS32ToU16(int32_T value)
{
    if (value <= 0)
    {
        return 0U;
    }
    if (value >= (int32_T)MAX_uint16_T)
    {
        return MAX_uint16_T;
    }
    return (uint16_T)value;
}

static uint16_T SOC_Interface_ClampU32ToU16(uint32_T value)
{
    return (value > (uint32_T)MAX_uint16_T) ? MAX_uint16_T : (uint16_T)value;
}

static int16_T SOC_Interface_ClampS32ToS16(int32_T value)
{
    if (value > (int32_T)MAX_int16_T)
    {
        return MAX_int16_T;
    }
    if (value < (int32_T)MIN_int16_T)
    {
        return MIN_int16_T;
    }
    return (int16_T)value;
}

static int16_t SOC_Interface_ClampS64ToS16(int64_t value)
{
    if (value > (int64_t)INT16_MAX)
    {
        return INT16_MAX;
    }
    if (value < (int64_t)INT16_MIN)
    {
        return INT16_MIN;
    }
    return (int16_t)value;
}

static int32_t SOC_Interface_ClampU32ToS32(uint32_T value)
{
    return (value > (uint32_T)INT32_MAX) ? INT32_MAX : (int32_t)value;
}

static uint16_T SOC_Interface_Clamp1e4(uint16_T value)
{
    return (value > 10000U) ? 10000U : value;
}

static uint8_t SOC_Interface_PercentFrom1e4(uint16_T value)
{
    uint16_T percent;

    value = SOC_Interface_Clamp1e4(value);
    percent = (uint16_T)((value + 50U) / 100U);
    return (percent > 100U) ? 100U : (uint8_t)percent;
}

void SOC_Interface_Reset(void)
{
    (void)memset(&tSocPackGlobalInfo, 0, sizeof(tSocPackGlobalInfo));
    (void)memset(&tSocPackInputInfo, 0, sizeof(tSocPackInputInfo));
    (void)memset(&tSocPackOutputInfo, 0, sizeof(tSocPackOutputInfo));

    tSocPackInputInfo.Vsx_rcvSCU_fail = 1U;
    tSocPackInputInfo.Vsx_NVMHisSumCapBusChk_fail = 1U;
    tSocPackInputInfo.Vsx_NVMCycNumBusChk_fail = 1U;
    tSocPackInputInfo.Vsx_NVMSohBusChk_fail = 1U;
    tSocPackInputInfo.Vxx_BOL_soh_FCC = 1000U;
    sNvmSavePending = 0U;
}

int32_T SOC_Interface_GetChargePositiveCurrentMa(void)
{
    int32_t current_ma;

    current_ma = DataCenter_GetBqProtectionCurrentMa();
    return (int32_T)current_ma;
}

void SOC_Interface_RefreshInputs(uint8_T source_valid, uint32_T relax_time_s)
{
    uint8_T full_charge;
    uint8_T full_discharge;

    full_charge = (gDataCenter.SoxIn.Vxx_FullBat_Flg != 0U) ? 1U : 0U;
    full_discharge = (gDataCenter.SoxIn.Vxx_EmptyBat_Flg != 0U) ? 1U : 0U;
    if ((full_charge != 0U) && (full_discharge != 0U))
    {
        full_charge = 0U;
        full_discharge = 0U;
    }

    tSocPackInputInfo.Vsx_rcvSCU_fail = (source_valid != 0U) ? 0U : 1U;
    tSocPackInputInfo.Vxx_cell_v_max =
        SOC_Interface_ClampS32ToU16((int32_T)gDataCenter.FeatVolt.volt_max);
    tSocPackInputInfo.Vxx_cell_v_min =
        SOC_Interface_ClampS32ToU16((int32_T)gDataCenter.FeatVolt.volt_min);
    tSocPackInputInfo.Vxx_temp_min = (int16_T)gDataCenter.FeatTemp.t_min;
    tSocPackInputInfo.Vxx_pack_current = (source_valid != 0U) ?
        SOC_Interface_GetChargePositiveCurrentMa() : 0;
    tSocPackInputInfo.Vsx_FullChargeFlag = full_charge;
    tSocPackInputInfo.Vsx_FullDischargeFlag = full_discharge;
    tSocPackInputInfo.Vxx_SmallCurrentRelaxTime = relax_time_s;
    tSocPackInputInfo.Vxx_BOL_soh_FCC = 1000U;

    gDataCenter.SoxIn.Vsx_rcvSCU_fail = tSocPackInputInfo.Vsx_rcvSCU_fail;
    gDataCenter.SoxIn.Vxx_cell_voltMin = tSocPackInputInfo.Vxx_cell_v_min;
    gDataCenter.SoxIn.Vxx_cell_voltMax = tSocPackInputInfo.Vxx_cell_v_max;
    gDataCenter.SoxIn.Vsx_temMin = tSocPackInputInfo.Vxx_temp_min;
    gDataCenter.SoxIn.Vsx_pack_current =
        SOC_Interface_ClampS32ToS16(tSocPackInputInfo.Vxx_pack_current);
    gDataCenter.SoxIn.Vxx_FullBat_Flg = full_charge;
    gDataCenter.SoxIn.Vxx_EmptyBat_Flg = full_discharge;
    gDataCenter.SoxIn.Vxx_RlxTime = relax_time_s;
    gDataCenter.SoxIn.Vbx_Chging =
        (tSocPackInputInfo.Vxx_pack_current > 0) ? 1U : 0U;
    gDataCenter.SoxIn.Vxx_NVMChk_fail =
        ((tSocPackInputInfo.Vsx_NVMHisSumCapBusChk_fail != 0U) ||
         (tSocPackInputInfo.Vsx_NVMCycNumBusChk_fail != 0U) ||
         (tSocPackInputInfo.Vsx_NVMSohBusChk_fail != 0U)) ? 1U : 0U;
    gDataCenter.SoxIn.Vxx_BOL_soh_FCC = 1000U;
}

void SOC_Interface_LoadNvm(const tSOC_NvmData_t *data, uint8_T valid)
{
    if ((data == (const tSOC_NvmData_t *)0) || (valid == 0U))
    {
        tSocPackInputInfo.Vsx_NVMHisSumCapBusChk_fail = 1U;
        tSocPackInputInfo.Vsx_NVMCycNumBusChk_fail = 1U;
        tSocPackInputInfo.Vsx_NVMSohBusChk_fail = 1U;
        return;
    }

    tSocPackInputInfo.Mxx_HisChgSumCap = data->HisChgSumCap;
    tSocPackInputInfo.Mxx_HisDisChgSumCap = data->HisDisChgSumCap;
    tSocPackInputInfo.Vsx_NVMHisSumCapBusChk_fail = 0U;

    if (data->HisSumCycNum < 60000U)
    {
        tSocPackInputInfo.Mxx_HisSumCycNum = data->HisSumCycNum;
        tSocPackInputInfo.Mxx_delta_tsoc_Cyc = data->delta_tsoc_Cyc;
        tSocPackInputInfo.Mxx_CycNum_FCC = data->CycNum_FCC;
        tSocPackInputInfo.Vsx_NVMCycNumBusChk_fail = 0U;
    }
    else
    {
        tSocPackInputInfo.Vsx_NVMCycNumBusChk_fail = 1U;
    }

    if ((data->soh_FCC >= 300U) && (data->soh_FCC <= 1000U) &&
        (data->soh_FCC_Coefficient <= 100U))
    {
        tSocPackInputInfo.Mxx_soh_FCC = data->soh_FCC;
        tSocPackInputInfo.Mxx_soh_FCC_Coefficient =
            data->soh_FCC_Coefficient;
        tSocPackInputInfo.Vsx_NVMSohBusChk_fail = 0U;
    }
    else
    {
        tSocPackInputInfo.Vsx_NVMSohBusChk_fail = 1U;
    }
}

void SOC_Interface_ExportNvm(tSOC_NvmData_t *data)
{
    if (data == (tSOC_NvmData_t *)0)
    {
        return;
    }

    data->HisChgSumCap = tSocPackOutputInfo.Sxx_HisChgSumCap;
    data->HisDisChgSumCap = tSocPackOutputInfo.Sxx_HisDisChgSumCap;
    data->HisSumCycNum = tSocPackOutputInfo.Sxx_HisSumCycNum;
    data->CycNum_FCC = tSocPackOutputInfo.Sxx_CycNum_FCC;
    data->delta_tsoc_Cyc = tSocPackOutputInfo.Sxx_delta_tsoc_Cyc;
    data->soh_FCC = tSocPackOutputInfo.Sxx_soh_FCC;
    data->soh_FCC_Coefficient =
        tSocPackOutputInfo.Sxx_soh_FCC_Coefficient;
}

void SOC_Interface_PublishOutputs(void)
{
    uint16_T soc_raw;
    uint16_T soh_raw;
    uint16_T soh_fcc;
    uint32_T design_capacity;
    uint32_T fcc;
    uint32_T remaining_capacity;
    int64_t passed_capacity;

    soc_raw = SOC_Interface_Clamp1e4(tSocPackOutputInfo.Sxx_tsoc_disp);
    soh_raw = SOC_Interface_Clamp1e4(tSocPackOutputInfo.Vxx_pack_soh_disp);
    soh_fcc = tSocPackOutputInfo.Sxx_soh_FCC;
    if (soh_fcc == 0U)
    {
        soh_fcc = tSocPackGlobalInfo.U16_gSOH_FCC;
    }
    if (soh_raw == 0U)
    {
        soh_raw = (soh_fcc == 0U) ? 10000U :
            SOC_Interface_Clamp1e4((uint16_T)(soh_fcc * 10U));
    }

    design_capacity = DR19_DESIGN_CAPACITY_MAH;
    fcc = (tSocPackOutputInfo.Vxx_FCC != 0U) ?
        tSocPackOutputInfo.Vxx_FCC : design_capacity;
    remaining_capacity = (uint32_T)
        ((((uint64_t)fcc * (uint64_t)soc_raw) + 5000ULL) / 10000ULL);

    passed_capacity = (int64_t)tSocPackOutputInfo.Vxx_PackChgIntgCap -
        (int64_t)tSocPackOutputInfo.Vxx_PackDisChgIntgCap;

    gDataCenter.FeatSOC.soc = SOC_Interface_PercentFrom1e4(soc_raw);
    gDataCenter.FeatSOC.soh = SOC_Interface_PercentFrom1e4(soh_raw);
    gDataCenter.FeatSOC.cycle =
        SOC_Interface_ClampU32ToU16(tSocPackOutputInfo.Sxx_HisSumCycNum);
    gDataCenter.FeatSOC.cap_design = design_capacity;
    gDataCenter.FeatSOC.cap_fcc = fcc;
    gDataCenter.FeatSOC.cap_rm = remaining_capacity;
    gDataCenter.FeatSOC.reserved = 0U;

    gDataCenter.SoxOut.Vxx_SOC = soc_raw;
    gDataCenter.SoxOut.Vxx_passedCap =
        SOC_Interface_ClampS64ToS16(passed_capacity);
    gDataCenter.SoxOut.Vxx_dSocSum =
        SOC_Interface_ClampS32ToS16(
            (int32_T)tSocPackOutputInfo.Sxx_delta_tsoc_Cyc);
    gDataCenter.SoxOut.Vxx_cycNum =
        SOC_Interface_ClampU32ToU16(tSocPackOutputInfo.Sxx_HisSumCycNum);
    gDataCenter.SoxOut.Vxx_saveFlg = sNvmSavePending;
    gDataCenter.SoxOut.Vxx_Fcc = SOC_Interface_ClampU32ToS32(fcc);
    gDataCenter.SoxOut.Vxx_qMax =
        SOC_Interface_ClampU32ToS32(design_capacity);
    gDataCenter.SoxOut.Vxx_pack_soh_disp = soh_raw;
    gDataCenter.SoxOut.Sxx_soh_FCC = soh_fcc;
    gDataCenter.SoxOut.Sxx_soh_FCC_Coefficient =
        tSocPackOutputInfo.Sxx_soh_FCC_Coefficient;
    gDataCenter.SoxOut.Sxx_CycNum_FCC =
        tSocPackOutputInfo.Sxx_CycNum_FCC;

    gDataCenter.SoxMid.U16_remSoc = soc_raw;
    gDataCenter.SoxMid.Vxx_batSteady =
        (tSocPackInputInfo.Vxx_SmallCurrentRelaxTime >= 3600U) ? 1U : 0U;
    gDataCenter.SoxMid.DODpass = (uint16_T)(10000U - soc_raw);

    gDataCenter.SoxInit.Vsx_pack_current_wkup =
        SOC_Interface_ClampS32ToS16(tSocPackInputInfo.Vxx_pack_current);
    gDataCenter.SoxInit.Vxx_SOC_wkup =
        SOC_Interface_ClampS32ToS16(
            (int32_T)tSocPackOutputInfo.Vxx_tsoc_disp_wkup);
    gDataCenter.SoxInit.Vxx_DOD_wkup =
        (uint16_T)(10000U -
            SOC_Interface_Clamp1e4(tSocPackOutputInfo.Vxx_tsoc_disp_wkup));
    gDataCenter.SoxInit.cell_voltMax_wkup =
        tSocPackInputInfo.Vxx_cell_v_max;
    gDataCenter.SoxInit.cell_voltMin_wkup =
        tSocPackInputInfo.Vxx_cell_v_min;

    gDataCenter.SoxStore.Mxx_SOC = soc_raw;
    gDataCenter.SoxStore.Mxx_dSocSum =
        SOC_Interface_ClampS32ToS16(
            (int32_T)tSocPackOutputInfo.Sxx_delta_tsoc_Cyc);
    gDataCenter.SoxStore.Mxx_cycNum =
        SOC_Interface_ClampU32ToU16(tSocPackOutputInfo.Sxx_HisSumCycNum);
    gDataCenter.SoxStore.Mxx_Fcc = SOC_Interface_ClampU32ToS32(fcc);
    gDataCenter.SoxStore.Mxx_qMax =
        SOC_Interface_ClampU32ToS32(design_capacity);
    gDataCenter.SoxStore.Mxx_soh_FCC = soh_fcc;
    gDataCenter.SoxStore.Mxx_CycNum_FCC =
        tSocPackOutputInfo.Sxx_CycNum_FCC;
    gDataCenter.SoxStore.Mxx_soh_FCC_Coefficient =
        tSocPackOutputInfo.Sxx_soh_FCC_Coefficient;
}

uint8_T SOC_Interface_IsNvmSavePending(void)
{
    return sNvmSavePending;
}

void SOC_Interface_AcknowledgeNvmSave(void)
{
    sNvmSavePending = 0U;
    gDataCenter.SoxOut.Vxx_saveFlg = 0U;
}

#define SOC_DEFINE_RW(type_, set_, get_, object_, member_) \
    void set_(type_ value)                                  \
    {                                                       \
        (object_).member_ = value;                          \
    }                                                       \
    type_ get_(void)                                        \
    {                                                       \
        return (object_).member_;                           \
    }

#define SOC_DEFINE_RO(type_, get_, object_, member_) \
    type_ get_(void)                                 \
    {                                                \
        return (object_).member_;                    \
    }

SOC_DEFINE_RW(int32_T, Set_S32_gPackBSOC, Get_S32_gPackBSOC,
              tSocPackGlobalInfo, S32_gPackBSOC)
SOC_DEFINE_RW(uint32_T, Set_U32_gHisSumCycNum, Get_U32_gHisSumCycNum,
              tSocPackGlobalInfo, U32_gHisSumCycNum)
SOC_DEFINE_RW(uint32_T, Set_U32_gPackHisChgCap, Get_U32_gPackHisChgCap,
              tSocPackGlobalInfo, U32_gPackHisChgCap)
SOC_DEFINE_RW(uint32_T, Set_U32_gPackHisDisChgCap, Get_U32_gPackHisDisChgCap,
              tSocPackGlobalInfo, U32_gPackHisDisChgCap)
SOC_DEFINE_RW(uint16_T, Set_U16_gSOH_FCC, Get_U16_gSOH_FCC,
              tSocPackGlobalInfo, U16_gSOH_FCC)
SOC_DEFINE_RW(uint8_T, Set_U8_gSOH_FCC_Coefficient,
              Get_U8_gSOH_FCC_Coefficient,
              tSocPackGlobalInfo, U8_gSOH_FCC_Coefficient)
SOC_DEFINE_RW(uint16_T, Set_U16_gPackTSOCDisp, Get_U16_gPackTSOCDisp,
              tSocPackGlobalInfo, U16_gPackTSOCDisp)

SOC_DEFINE_RO(uint8_T, Get_Vsx_rcvSCU_fail,
              tSocPackInputInfo, Vsx_rcvSCU_fail)
SOC_DEFINE_RO(uint16_T, Get_Vxx_cell_v_max,
              tSocPackInputInfo, Vxx_cell_v_max)
SOC_DEFINE_RO(uint16_T, Get_Vxx_cell_v_min,
              tSocPackInputInfo, Vxx_cell_v_min)
SOC_DEFINE_RO(int16_T, Get_Vxx_temp_min,
              tSocPackInputInfo, Vxx_temp_min)
SOC_DEFINE_RO(uint8_T, Get_Vsx_NVMHisSumCapBusChk_fail,
              tSocPackInputInfo, Vsx_NVMHisSumCapBusChk_fail)
SOC_DEFINE_RO(uint32_T, Get_Mxx_HisChgSumCap,
              tSocPackInputInfo, Mxx_HisChgSumCap)
SOC_DEFINE_RO(uint32_T, Get_Mxx_HisDisChgSumCap,
              tSocPackInputInfo, Mxx_HisDisChgSumCap)
SOC_DEFINE_RO(uint8_T, Get_Vsx_NVMCycNumBusChk_fail,
              tSocPackInputInfo, Vsx_NVMCycNumBusChk_fail)
SOC_DEFINE_RO(uint32_T, Get_Mxx_HisSumCycNum,
              tSocPackInputInfo, Mxx_HisSumCycNum)
SOC_DEFINE_RO(uint16_T, Get_Mxx_delta_tsoc_Cyc,
              tSocPackInputInfo, Mxx_delta_tsoc_Cyc)
SOC_DEFINE_RO(uint8_T, Get_Vsx_NVMSohBusChk_fail,
              tSocPackInputInfo, Vsx_NVMSohBusChk_fail)
SOC_DEFINE_RO(uint16_T, Get_Mxx_soh_FCC,
              tSocPackInputInfo, Mxx_soh_FCC)
SOC_DEFINE_RO(uint8_T, Get_Mxx_soh_FCC_Coefficient,
              tSocPackInputInfo, Mxx_soh_FCC_Coefficient)
SOC_DEFINE_RO(int32_T, Get_Vxx_pack_current,
              tSocPackInputInfo, Vxx_pack_current)
SOC_DEFINE_RO(uint8_T, Get_Vsx_FullChargeFlag,
              tSocPackInputInfo, Vsx_FullChargeFlag)
SOC_DEFINE_RO(uint32_T, Get_Vxx_SmallCurrentRelaxTime,
              tSocPackInputInfo, Vxx_SmallCurrentRelaxTime)
SOC_DEFINE_RO(uint8_T, Get_Vsx_FullDischargeFlag,
              tSocPackInputInfo, Vsx_FullDischargeFlag)
SOC_DEFINE_RO(uint16_T, Get_Vxx_BOL_soh_FCC,
              tSocPackInputInfo, Vxx_BOL_soh_FCC)
SOC_DEFINE_RO(uint32_T, Get_Mxx_CycNum_FCC,
              tSocPackInputInfo, Mxx_CycNum_FCC)

SOC_DEFINE_RW(uint8_T, Set_Vsx_gSOCInitCalcStartFlag,
              get_Vsx_gSOCInitCalcStartFlag,
              tSocPackOutputInfo, Vsx_gSOCInitCalcStartFlag)
SOC_DEFINE_RW(int16_T, Set_Vxx_pack_bsoc_wkup, get_Vxx_pack_bsoc_wkup,
              tSocPackOutputInfo, Vxx_pack_bsoc_wkup)
SOC_DEFINE_RW(uint16_T, Set_Vxx_tsoc_disp_wkup, get_Vxx_tsoc_disp_wkup,
              tSocPackOutputInfo, Vxx_tsoc_disp_wkup)
SOC_DEFINE_RW(uint8_T, Set_Vsx_gBSOCIntgStartFlag,
              get_Vsx_gBSOCIntgStartFlag,
              tSocPackOutputInfo, Vsx_gBSOCIntgStartFlag)
SOC_DEFINE_RW(int32_T, Set_Vxx_cell_current, get_Vxx_cell_current,
              tSocPackOutputInfo, Vxx_cell_current)
SOC_DEFINE_RW(uint32_T, Set_Vxx_PackChgIntgCap, get_Vxx_PackChgIntgCap,
              tSocPackOutputInfo, Vxx_PackChgIntgCap)
SOC_DEFINE_RW(uint32_T, Set_Vxx_PackDisChgIntgCap,
              get_Vxx_PackDisChgIntgCap,
              tSocPackOutputInfo, Vxx_PackDisChgIntgCap)
SOC_DEFINE_RW(int32_T, Set_Vxx_IntgBSOC, get_Vxx_IntgBSOC,
              tSocPackOutputInfo, Vxx_IntgBSOC)
SOC_DEFINE_RW(uint8_T, Set_Vsx_gHisCapCalcStartFlag,
              get_Vsx_gHisCapCalcStartFlag,
              tSocPackOutputInfo, Vsx_gHisCapCalcStartFlag)
SOC_DEFINE_RW(uint32_T, Set_Sxx_HisChgSumCap, get_Sxx_HisChgSumCap,
              tSocPackOutputInfo, Sxx_HisChgSumCap)
SOC_DEFINE_RW(uint32_T, Set_Sxx_HisDisChgSumCap, get_Sxx_HisDisChgSumCap,
              tSocPackOutputInfo, Sxx_HisDisChgSumCap)
SOC_DEFINE_RW(uint8_T, Set_Vsx_gBSOCCalcStartFlag,
              get_Vsx_gBSOCCalcStartFlag,
              tSocPackOutputInfo, Vsx_gBSOCCalcStartFlag)
SOC_DEFINE_RW(int16_T, Set_Sxx_pack_bsoc, get_Sxx_pack_bsoc,
              tSocPackOutputInfo, Sxx_pack_bsoc)
SOC_DEFINE_RW(uint8_T, Set_Vsx_BSOCCorrectionFlag,
              get_Vsx_BSOCCorrectionFlag,
              tSocPackOutputInfo, Vsx_BSOCCorrectionFlag)
SOC_DEFINE_RW(uint8_T, Set_Vsx_gTSOCCalcStartFlag,
              get_Vsx_gTSOCCalcStartFlag,
              tSocPackOutputInfo, Vsx_gTSOCCalcStartFlag)
SOC_DEFINE_RW(int16_T, Set_Vxx_pack_tsoc, get_Vxx_pack_tsoc,
              tSocPackOutputInfo, Vxx_pack_tsoc)
SOC_DEFINE_RW(uint8_T, Set_Vsx_gTSOCDispCalcStartFlag,
              get_Vsx_gTSOCDispCalcStartFlag,
              tSocPackOutputInfo, Vsx_gTSOCDispCalcStartFlag)
SOC_DEFINE_RW(uint16_T, Set_Sxx_tsoc_disp, get_Sxx_tsoc_disp,
              tSocPackOutputInfo, Sxx_tsoc_disp)
SOC_DEFINE_RW(uint8_T, Set_Vsx_gEDVCorrectionStartFlag,
              get_Vsx_gEDVCorrectionStartFlag,
              tSocPackOutputInfo, Vsx_gEDVCorrectionStartFlag)
SOC_DEFINE_RW(uint16_T, Set_Vxx_CV_Est, get_Vxx_CV_Est,
              tSocPackOutputInfo, Vxx_CV_Est)
SOC_DEFINE_RW(uint8_T, Set_Vsx_gCycNumCalcStartFlag,
              get_Vsx_gCycNumCalcStartFlag,
              tSocPackOutputInfo, Vsx_gCycNumCalcStartFlag)
SOC_DEFINE_RW(uint16_T, Set_Sxx_delta_tsoc_disp, get_Sxx_delta_tsoc_disp,
              tSocPackOutputInfo, Sxx_delta_tsoc_Cyc)
SOC_DEFINE_RW(uint32_T, Set_Sxx_HisSumCycNum, get_Sxx_HisSumCycNum,
              tSocPackOutputInfo, Sxx_HisSumCycNum)
SOC_DEFINE_RW(uint8_T, Set_Vsx_gFCCCalcStartFlag,
              get_Vsx_gFCCCalcStartFlag,
              tSocPackOutputInfo, Vsx_gFCCCalcStartFlag)
SOC_DEFINE_RW(uint32_T, Set_Vsx_Fcc_update_flag, get_Vsx_Fcc_update_flag,
              tSocPackOutputInfo, Vxx_Update_FCC)
SOC_DEFINE_RW(uint8_T, Set_Vsx_gSOHCalcStartFlag,
              get_Vsx_gSOHCalcStartFlag,
              tSocPackOutputInfo, Vsx_gSOHCalcStartFlag)
SOC_DEFINE_RW(uint32_T, Set_Vxx_FCC, get_Vxx_FCC,
              tSocPackOutputInfo, Vxx_FCC)
SOC_DEFINE_RW(uint16_T, Set_Vxx_pack_soh, get_Vxx_pack_soh,
              tSocPackOutputInfo, Vxx_pack_soh)
SOC_DEFINE_RW(uint16_T, Set_Vxx_pack_soh_disp, get_Vxx_pack_soh_disp,
              tSocPackOutputInfo, Vxx_pack_soh_disp)
SOC_DEFINE_RW(uint16_T, Set_Sxx_soh_FCC, get_Sxx_soh_FCC,
              tSocPackOutputInfo, Sxx_soh_FCC)
SOC_DEFINE_RW(uint8_T, Set_Sxx_soh_FCC_Coefficient,
              get_Sxx_soh_FCC_Coefficient,
              tSocPackOutputInfo, Sxx_soh_FCC_Coefficient)
SOC_DEFINE_RW(uint8_T, Set_Vsx_gDataStoreTaskStartFlag,
              get_Vsx_gDataStoreTaskStartFlag,
              tSocPackOutputInfo, Vsx_gDataStoreTaskStartFlag)
SOC_DEFINE_RW(uint32_T, Set_Sxx_CycNum_FCC, get_Sxx_CycNum_FCC,
              tSocPackOutputInfo, Sxx_CycNum_FCC)

void Set_Vsx_NVMStoreFlag(uint8_T value)
{
    tSocPackOutputInfo.Vsx_NVMStoreFlag = value;
    if (value != 0U)
    {
        sNvmSavePending = 1U;
    }
}

uint8_T get_Vsx_NVMStoreFlag(void)
{
    return tSocPackOutputInfo.Vsx_NVMStoreFlag;
}

#undef SOC_DEFINE_RO
#undef SOC_DEFINE_RW
