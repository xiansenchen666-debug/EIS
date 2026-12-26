#ifndef SOC_INTERFACE_H
#define SOC_INTERFACE_H

#include "rtwtypes.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DEF_CELL_VH_THR ((uint16_T)4200U)
#define DEF_CELL_VL_THR ((uint16_T)3200U)

/* Runtime SOC objects are kept naturally aligned on Cortex-M4.  The original
   application packed these structures because it transmitted their raw bytes;
   this target uses accessors instead, so packing only creates fault-prone
   unaligned LDR/STR instructions without providing a wire-format benefit. */
typedef struct
{
    int32_T S32_gPackBSOC;
    uint32_T U32_gHisSumCycNum;
    uint32_T U32_gPackHisChgCap;
    uint32_T U32_gPackHisDisChgCap;
    uint16_T U16_gSOH_FCC;
    uint8_T U8_gSOH_FCC_Coefficient;
    uint16_T U16_gPackTSOCDisp;
} t_SocPackGlobalInfoTypeDef;

typedef struct
{
    uint8_T Vsx_rcvSCU_fail;
    uint16_T Vxx_cell_v_max;
    uint16_T Vxx_cell_v_min;
    int16_T Vxx_temp_min;
    uint8_T Vsx_NVMHisSumCapBusChk_fail;
    uint32_T Mxx_HisChgSumCap;
    uint32_T Mxx_HisDisChgSumCap;
    uint8_T Vsx_NVMCycNumBusChk_fail;
    uint32_T Mxx_HisSumCycNum;
    uint16_T Mxx_delta_tsoc_Cyc;
    uint8_T Vsx_NVMSohBusChk_fail;
    uint16_T Mxx_soh_FCC;
    uint8_T Mxx_soh_FCC_Coefficient;
    int32_T Vxx_pack_current;
    uint8_T Vsx_FullChargeFlag;
    uint32_T Vxx_SmallCurrentRelaxTime;
    uint8_T Vsx_FullDischargeFlag;
    uint16_T Vxx_BOL_soh_FCC;
    uint32_T Mxx_CycNum_FCC;
} t_SocPackInputInfoTypeDef;

typedef struct
{
    uint8_T Vsx_gSOCInitCalcStartFlag;
    int16_T Vxx_pack_bsoc_wkup;
    uint16_T Vxx_tsoc_disp_wkup;
    uint8_T Vsx_gBSOCIntgStartFlag;
    int32_T Vxx_cell_current;
    uint32_T Vxx_PackChgIntgCap;
    uint32_T Vxx_PackDisChgIntgCap;
    int32_T Vxx_IntgBSOC;
    uint8_T Vsx_gHisCapCalcStartFlag;
    uint32_T Sxx_HisChgSumCap;
    uint32_T Sxx_HisDisChgSumCap;
    uint8_T Vsx_gBSOCCalcStartFlag;
    int16_T Sxx_pack_bsoc;
    uint8_T Vsx_BSOCCorrectionFlag;
    uint8_T Vsx_gTSOCCalcStartFlag;
    int16_T Vxx_pack_tsoc;
    uint8_T Vsx_gTSOCDispCalcStartFlag;
    uint16_T Sxx_tsoc_disp;
    uint8_T Vsx_gEDVCorrectionStartFlag;
    uint16_T Vxx_CV_Est;
    uint8_T Vsx_gCycNumCalcStartFlag;
    uint16_T Sxx_delta_tsoc_Cyc;
    uint32_T Sxx_HisSumCycNum;
    uint8_T Vsx_gFCCCalcStartFlag;
    uint32_T Vxx_Update_FCC;
    uint8_T Vsx_gSOHCalcStartFlag;
    uint32_T Vxx_FCC;
    uint16_T Vxx_pack_soh;
    uint16_T Vxx_pack_soh_disp;
    uint16_T Sxx_soh_FCC;
    uint8_T Sxx_soh_FCC_Coefficient;
    uint8_T Vsx_gDataStoreTaskStartFlag;
    uint8_T Vsx_NVMStoreFlag;
    uint32_T Sxx_CycNum_FCC;
} t_SocPackOutPutInfoTypeDef;

/* Complete SOC history payload. Keep its persistent 21-byte NVM ABI stable;
   the storage layer owns CRC and wear levelling. */
#pragma pack(push, 1)
typedef struct
{
    uint32_T HisChgSumCap;
    uint32_T HisDisChgSumCap;
    uint32_T HisSumCycNum;
    uint32_T CycNum_FCC;
    uint16_T delta_tsoc_Cyc;
    uint16_T soh_FCC;
    uint8_T soh_FCC_Coefficient;
} tSOC_NvmData_t;

#pragma pack(pop)

extern t_SocPackGlobalInfoTypeDef tSocPackGlobalInfo;
extern t_SocPackInputInfoTypeDef tSocPackInputInfo;
extern t_SocPackOutPutInfoTypeDef tSocPackOutputInfo;

void SOC_Interface_Reset(void);
void SOC_Interface_RefreshInputs(uint8_T source_valid, uint32_T relax_time_s);
/* The generated algorithm always receives charge-positive pack current. */
int32_T SOC_Interface_GetChargePositiveCurrentMa(void);
void SOC_Interface_LoadNvm(const tSOC_NvmData_t *data, uint8_T valid);
void SOC_Interface_ExportNvm(tSOC_NvmData_t *data);
void SOC_Interface_PublishOutputs(void);
uint8_T SOC_Interface_IsNvmSavePending(void);
void SOC_Interface_AcknowledgeNvmSave(void);

int32_T Get_S32_gPackBSOC(void);
void Set_S32_gPackBSOC(int32_T value);
uint32_T Get_U32_gHisSumCycNum(void);
void Set_U32_gHisSumCycNum(uint32_T value);
uint32_T Get_U32_gPackHisChgCap(void);
void Set_U32_gPackHisChgCap(uint32_T value);
uint32_T Get_U32_gPackHisDisChgCap(void);
void Set_U32_gPackHisDisChgCap(uint32_T value);
uint16_T Get_U16_gSOH_FCC(void);
void Set_U16_gSOH_FCC(uint16_T value);
uint8_T Get_U8_gSOH_FCC_Coefficient(void);
void Set_U8_gSOH_FCC_Coefficient(uint8_T value);
uint16_T Get_U16_gPackTSOCDisp(void);
void Set_U16_gPackTSOCDisp(uint16_T value);

uint8_T Get_Vsx_rcvSCU_fail(void);
uint16_T Get_Vxx_cell_v_max(void);
uint16_T Get_Vxx_cell_v_min(void);
int16_T Get_Vxx_temp_min(void);
uint8_T Get_Vsx_NVMHisSumCapBusChk_fail(void);
uint32_T Get_Mxx_HisChgSumCap(void);
uint32_T Get_Mxx_HisDisChgSumCap(void);
uint8_T Get_Vsx_NVMCycNumBusChk_fail(void);
uint32_T Get_Mxx_HisSumCycNum(void);
uint16_T Get_Mxx_delta_tsoc_Cyc(void);
uint8_T Get_Vsx_NVMSohBusChk_fail(void);
uint16_T Get_Mxx_soh_FCC(void);
uint8_T Get_Mxx_soh_FCC_Coefficient(void);
int32_T Get_Vxx_pack_current(void);
uint8_T Get_Vsx_FullChargeFlag(void);
uint32_T Get_Vxx_SmallCurrentRelaxTime(void);
uint8_T Get_Vsx_FullDischargeFlag(void);
uint16_T Get_Vxx_BOL_soh_FCC(void);
uint32_T Get_Mxx_CycNum_FCC(void);

void Set_Vsx_gSOCInitCalcStartFlag(uint8_T value);
uint8_T get_Vsx_gSOCInitCalcStartFlag(void);
void Set_Vxx_pack_bsoc_wkup(int16_T value);
int16_T get_Vxx_pack_bsoc_wkup(void);
void Set_Vxx_tsoc_disp_wkup(uint16_T value);
uint16_T get_Vxx_tsoc_disp_wkup(void);
void Set_Vsx_gBSOCIntgStartFlag(uint8_T value);
uint8_T get_Vsx_gBSOCIntgStartFlag(void);
void Set_Vxx_cell_current(int32_T value);
int32_T get_Vxx_cell_current(void);
void Set_Vxx_PackChgIntgCap(uint32_T value);
uint32_T get_Vxx_PackChgIntgCap(void);
void Set_Vxx_PackDisChgIntgCap(uint32_T value);
uint32_T get_Vxx_PackDisChgIntgCap(void);
void Set_Vxx_IntgBSOC(int32_T value);
int32_T get_Vxx_IntgBSOC(void);
void Set_Vsx_gHisCapCalcStartFlag(uint8_T value);
uint8_T get_Vsx_gHisCapCalcStartFlag(void);
void Set_Sxx_HisChgSumCap(uint32_T value);
uint32_T get_Sxx_HisChgSumCap(void);
void Set_Sxx_HisDisChgSumCap(uint32_T value);
uint32_T get_Sxx_HisDisChgSumCap(void);
void Set_Vsx_gBSOCCalcStartFlag(uint8_T value);
uint8_T get_Vsx_gBSOCCalcStartFlag(void);
void Set_Sxx_pack_bsoc(int16_T value);
int16_T get_Sxx_pack_bsoc(void);
void Set_Vsx_BSOCCorrectionFlag(uint8_T value);
uint8_T get_Vsx_BSOCCorrectionFlag(void);
void Set_Vsx_gTSOCCalcStartFlag(uint8_T value);
uint8_T get_Vsx_gTSOCCalcStartFlag(void);
void Set_Vxx_pack_tsoc(int16_T value);
int16_T get_Vxx_pack_tsoc(void);
void Set_Vsx_gTSOCDispCalcStartFlag(uint8_T value);
uint8_T get_Vsx_gTSOCDispCalcStartFlag(void);
void Set_Sxx_tsoc_disp(uint16_T value);
uint16_T get_Sxx_tsoc_disp(void);
void Set_Vsx_gEDVCorrectionStartFlag(uint8_T value);
uint8_T get_Vsx_gEDVCorrectionStartFlag(void);
void Set_Vxx_CV_Est(uint16_T value);
uint16_T get_Vxx_CV_Est(void);
void Set_Vsx_gCycNumCalcStartFlag(uint8_T value);
uint8_T get_Vsx_gCycNumCalcStartFlag(void);
void Set_Sxx_delta_tsoc_disp(uint16_T value);
uint16_T get_Sxx_delta_tsoc_disp(void);
void Set_Sxx_HisSumCycNum(uint32_T value);
uint32_T get_Sxx_HisSumCycNum(void);
void Set_Vsx_gFCCCalcStartFlag(uint8_T value);
uint8_T get_Vsx_gFCCCalcStartFlag(void);
void Set_Vsx_Fcc_update_flag(uint32_T value);
uint32_T get_Vsx_Fcc_update_flag(void);
void Set_Vsx_gSOHCalcStartFlag(uint8_T value);
uint8_T get_Vsx_gSOHCalcStartFlag(void);
void Set_Vxx_FCC(uint32_T value);
uint32_T get_Vxx_FCC(void);
void Set_Vxx_pack_soh(uint16_T value);
uint16_T get_Vxx_pack_soh(void);
void Set_Vxx_pack_soh_disp(uint16_T value);
uint16_T get_Vxx_pack_soh_disp(void);
void Set_Sxx_soh_FCC(uint16_T value);
uint16_T get_Sxx_soh_FCC(void);
void Set_Sxx_soh_FCC_Coefficient(uint8_T value);
uint8_T get_Sxx_soh_FCC_Coefficient(void);
void Set_Vsx_gDataStoreTaskStartFlag(uint8_T value);
uint8_T get_Vsx_gDataStoreTaskStartFlag(void);
void Set_Vsx_NVMStoreFlag(uint8_T value);
uint8_T get_Vsx_NVMStoreFlag(void);
void Set_Sxx_CycNum_FCC(uint32_T value);
uint32_T get_Sxx_CycNum_FCC(void);

#ifdef __cplusplus
}
#endif

#endif
