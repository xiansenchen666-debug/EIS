/*
 * File: SOC.h
 *
 * Code generated for Simulink model 'SOC'.
 *
 * Model version                  : 1.03-LS
 * Simulink Coder version         : 25.2 (R2025b) 28-Jul-2025
 * C/C++ source code generated on : Tue Jun 23 15:01:24 2026
 *
 * Target selection: ert.tlc
 * Embedded hardware selection: ARM Compatible->ARM Cortex
 * Code generation objectives: Unspecified
 * Validation result: Not run
 */

#ifndef SOC_h_
#define SOC_h_
#ifndef SOC_COMMON_INCLUDES_
#define SOC_COMMON_INCLUDES_
#include "rtwtypes.h"
#endif                                 /* SOC_COMMON_INCLUDES_ */

#include <stddef.h>
#include <string.h>

/* Includes for objects with custom storage classes */
#include "SOC_Para.h"
#include "SOC_Interface.h"

/* Macros for accessing real-time model data structure */
#ifndef rtmGetErrorStatus
#define rtmGetErrorStatus(rtm)         ((rtm)->errorStatus)
#endif

#ifndef rtmSetErrorStatus
#define rtmSetErrorStatus(rtm, val)    ((rtm)->errorStatus = (val))
#endif

/* Forward declaration for rtModel */
typedef struct tag_RTM_SOC_T RT_MODEL_SOC_T;

/* Block states (default storage) for system '<S128>/Fcn_TSOC_dispfollow' */
typedef struct {
  uint8_T UnitDelay_DSTATE;            /* '<S152>/Unit Delay' */
} DW_Fcn_TSOC_dispfollow_SOC_T;

/* Block signals (default storage) */
typedef struct {
  uint32_T Sxx_CycNum_FCC;             /* '<S111>/CycNum_FccLast' */
  uint32_T Vxx_HisChgSumCap_wkup;      /* '<S89>/HisSumCapInit' */
  uint32_T Vxx_HisDisChgSumCap_wkup;   /* '<S89>/HisSumCapInit' */
  uint32_T Vxx_HisSumCycNum_wkup;      /* '<S89>/HisCycNumInit1' */
  uint32_T Vxx_CycNum_FCC_wkup;        /* '<S89>/HisCycNumInit1' */
  uint32_T Vxx_Update_FCC;             /* '<S49>/FCCCalc' */
  int32_T Vxx_pack_bsoc_1e5;           /* '<S15>/BSOCIntegrationCalc' */
  uint16_T Sxx_tsoc_disp;              /* '<S126>/TSOCDispCalc' */
  uint16_T Sxx_soh_FCC;                /* '<S107>/SOH_FCC_Calc' */
  uint16_T Vxx_soh_FCC_wkup;           /* '<S89>/SOHInit' */
  uint16_T Vxx_delta_tsoc_disp_wkup;   /* '<S89>/HisCycNumInit1' */
  uint16_T Vxx_CV_Est;                 /* '<S41>/EDVCorrection' */
  uint16_T Sxx_delta_tsoc_disp;        /* '<S31>/CycNumCalc' */
  uint16_T Vxx_Corrected_tsoc;         /* '<S15>/BSOCIntegrationCalc' */
  uint8_T Sxx_soh_FCC_Coefficient;     /* '<S107>/SOHFCC_CoefficientCalc' */
  uint8_T Vxx_soh_FCC_Coefficient_wkup;/* '<S89>/SOHInit' */
  uint8_T Vsx_Fcc_update_flag;         /* '<S49>/FCCCalc' */
  uint8_T Switch_b;                    /* '<S41>/Switch' */
  uint8_T Vsx_BSOCCorrectionFlag;      /* '<S15>/BSOCIntegrationCalc' */
} B_SOC_T;

/* Block states (default storage) for system '<Root>' */
typedef struct {
  int32_T Delay_DSTATE;                /* '<S127>/Delay' */
  int32_T Delay_DSTATE_b;              /* '<S33>/Delay' */
  int32_T Delay1_DSTATE;               /* '<S75>/Delay1' */
  int32_T Delay_DSTATE_g;              /* '<S76>/Delay' */
  int32_T Delay_DSTATE_c;              /* '<S83>/Delay' */
  int32_T Delay_DSTATE_e;              /* '<S84>/Delay' */
  int32_T Delay_DSTATE_f;              /* '<S16>/Delay' */
  uint32_T Delay_DSTATE_j;             /* '<S59>/Delay' */
  uint32_T Delay_DSTATE_ja;            /* '<S60>/Delay' */
  uint32_T Delay1_DSTATE_e;            /* '<S81>/Delay1' */
  uint32_T Delay1_DSTATE_g;            /* '<S82>/Delay1' */
  int32_T OCVend;                      /* '<S41>/EDVCorrection' */
  uint32_T soh_FCC_u32;                /* '<S107>/SOH_FCC_Calc' */
  uint32_T FCC_PackHisChgCap_u32;      /* '<S49>/FCCCalc' */
  uint32_T FCC_PackHisDisChgCap_u32;   /* '<S49>/FCCCalc' */
  uint32_T WaitFcc_Cnt_u32;            /* '<S49>/FCCCalc' */
  uint32_T cnt_50s;                    /* '<S41>/EDVCorrection' */
  uint32_T SmallCurrentCounter_u32;    /* '<S15>/BSOCIntegrationCalc' */
  int16_T PackBSOC_Mark_s16;           /* '<S35>/DataStoreNVM' */
  uint16_T SOH_Cyc_last_u16;           /* '<S107>/SOHFCC_CoefficientCalc' */
  uint16_T cv_now;                     /* '<S41>/EDVCorrection' */
  uint16_T cnt_state;                  /* '<S41>/EDVCorrection' */
  uint16_T TSOC_disp_Mark_u16;         /* '<S35>/DataStoreNVM' */
  boolean_T Delay_DSTATE_i;            /* '<S75>/Delay' */
  uint8_T correctTimeCnt;              /* '<S126>/TSOCDispCalc' */
  uint8_T is_active_c22_SOC;           /* '<S126>/TSOCDispCalc' */
  uint8_T is_c22_SOC;                  /* '<S126>/TSOCDispCalc' */
  uint8_T is_active_c24_SOC;           /* '<S107>/SOH_FCC_Calc' */
  uint8_T is_c24_SOC;                  /* '<S107>/SOH_FCC_Calc' */
  uint8_T temporalCounter_i1;          /* '<S107>/SOH_FCC_Calc' */
  uint8_T is_active_c23_SOC;           /* '<S107>/SOHFCC_CoefficientCalc' */
  uint8_T is_c23_SOC;                  /* '<S107>/SOHFCC_CoefficientCalc' */
  uint8_T is_active_c16_SOC;           /* '<S111>/CycNum_FccLast' */
  uint8_T is_c16_SOC;                  /* '<S111>/CycNum_FccLast' */
  uint8_T is_active_c3_SOC;            /* '<S62>/Integration' */
  uint8_T is_c3_SOC;                   /* '<S62>/Integration' */
  uint8_T is_active_c1_SOC;            /* '<S61>/Integration' */
  uint8_T is_c1_SOC;                   /* '<S61>/Integration' */
  uint8_T is_active_c33_SOC;           /* '<S49>/FCCCalc' */
  uint8_T is_c33_SOC;                  /* '<S49>/FCCCalc' */
  uint8_T temporalCounter_i1_m;        /* '<S49>/FCCCalc' */
  uint8_T cvChgCnt;                    /* '<S41>/EDVCorrection' */
  uint8_T is_active_c18_SOC;           /* '<S41>/EDVCorrection' */
  uint8_T is_c18_SOC;                  /* '<S41>/EDVCorrection' */
  uint8_T is_active_c36_SOC;           /* '<S35>/DataStoreNVM' */
  uint8_T is_c36_SOC;                  /* '<S35>/DataStoreNVM' */
  uint8_T is_active_c7_SOC;            /* '<S31>/CycNumCalc' */
  uint8_T is_c7_SOC;                   /* '<S31>/CycNumCalc' */
  uint8_T is_active_c42_SOC;           /* '<S15>/BSOCIntegrationCalc' */
  uint8_T is_c42_SOC;                  /* '<S15>/BSOCIntegrationCalc' */
  uint8_T temporalCounter_i1_l;        /* '<S15>/BSOCIntegrationCalc' */
  boolean_T icLoad;                    /* '<S127>/Delay' */
  boolean_T icLoad_p;                  /* '<S33>/Delay' */
  boolean_T icLoad_e;                  /* '<S16>/Delay' */
  DW_Fcn_TSOC_dispfollow_SOC_T Fcn_TSOC_dispfollow;/* '<S128>/Fcn_TSOC_dispfollow' */
} DW_SOC_T;

/* Invariant block signals (default storage) */
typedef struct {
  const uint16_T Add6;                 /* '<S115>/Add6' */
} ConstB_SOC_T;

/* Constant parameters (default storage) */
typedef struct {
  /* Computed Parameter: nDLookupTable_bp01Data
   * Referenced by: '<S45>/n-D Lookup Table'
   */
  int32_T nDLookupTable_bp01Data[11];

  /* Computed Parameter: tab_SOC_Cur_Tem_EDV_dimSizes
   * Referenced by: '<S48>/tab_SOC_Cur_Tem_EDV'
   */
  uint32_T tab_SOC_Cur_Tem_EDV_dimSizes[3];

  /* Computed Parameter: tab_Tem_DeltaV_Rate_maxIndex
   * Referenced by: '<S47>/tab_Tem_DeltaV_Rate'
   */
  uint32_T tab_Tem_DeltaV_Rate_maxIndex[2];

  /* Computed Parameter: tab_Cur_Tem_Ratethr_maxIndex
   * Referenced by: '<S44>/tab_Cur_Tem_Ratethr'
   */
  uint32_T tab_Cur_Tem_Ratethr_maxIndex[2];

  /* Computed Parameter: tab_30_Cur_Tem_EDV_maxIndex
   * Referenced by: '<S44>/tab_30_Cur_Tem_EDV'
   */
  uint32_T tab_30_Cur_Tem_EDV_maxIndex[2];

  /* Computed Parameter: nDLookupTable_bp01Data_l
   * Referenced by: '<S46>/n-D Lookup Table'
   */
  int16_T nDLookupTable_bp01Data_l[3];

  /* Computed Parameter: nDLookupTable_tableData
   * Referenced by: '<S45>/n-D Lookup Table'
   */
  uint16_T nDLookupTable_tableData[11];

  /* Computed Parameter: nDLookupTable_tableData_n
   * Referenced by: '<S46>/n-D Lookup Table'
   */
  uint8_T nDLookupTable_tableData_n[3];
} ConstP_SOC_T;

/* Real-time Model Data Structure */
struct tag_RTM_SOC_T {
  const char_T * volatile errorStatus;
};

/* Imported (extern) block parameters */
extern tab_SOC_Cur_Tem_EDV Tab_SOC_Cur_Tem_EDV;/* Variable: tab_SOC_Cur_Tem_EDV
                                                * Referenced by: '<S48>/tab_SOC_Cur_Tem_EDV'
                                                */
extern tab_Tem_DeltaV_Rate Tab_Tem_DeltaV_Rate;/* Variable: tab_Tem_DeltaV_Rate
                                                * Referenced by: '<S47>/tab_Tem_DeltaV_Rate'
                                                */
extern tab_OCV_BSOC Tab_OCV_BSOC;      /* Variable: tab_OCV_BSOC
                                        * Referenced by:
                                        *   '<S98>/tab_OCV_BSOC'
                                        *   '<S23>/tab_OCV_BSOC'
                                        */
extern tab_30_Cur_Tem_EDV Tab_30_Cur_Tem_EDV;/* Variable: tab_30_Cur_Tem_EDV
                                              * Referenced by: '<S44>/tab_30_Cur_Tem_EDV'
                                              */
extern tab_Cyc_SOH Tab_Cyc_SOH;        /* Variable: tab_Cyc_SOH
                                        * Referenced by: '<S111>/tab_Cyc_SOH'
                                        */
extern tab_Cur_Tem_Ratethr Tab_Cur_Tem_Ratethr;/* Variable: tab_Cur_Tem_Ratethr
                                                * Referenced by: '<S44>/tab_Cur_Tem_Ratethr'
                                                */
extern tab_Tem_Cap Tab_Tem_Cap;        /* Variable: tab_Tem_Cap
                                        * Referenced by:
                                        *   '<S121>/tab_Tem_Cap'
                                        *   '<S54>/tab_Tem_Cap'
                                        *   '<S103>/tab_Tem_Cap'
                                        *   '<S27>/tab_Tem_Cap'
                                        */

/* Block signals (default storage) */
extern B_SOC_T SOC_B;

/* Block states (default storage) */
extern DW_SOC_T SOC_DW;
extern const ConstB_SOC_T SOC_ConstB;  /* constant block i/o */

/* Constant parameters (default storage) */
extern const ConstP_SOC_T SOC_ConstP;

/* Model entry point functions */
extern void SOC_initialize(void);

/* Exported entry point function */
extern void Fcn_BSOCCalcTask_100ms_2(void);

/* Exported entry point function */
extern void Fcn_BSOC_IntgTask_10ms(void);

/* Exported entry point function */
extern void Fcn_CycNumCalcTask_100ms_6(void);

/* Exported entry point function */
extern void Fcn_DataStoreNVMTask_1s_7(void);

/* Exported entry point function */
extern void Fcn_EDVCorrectionTask_100ms_5(void);

/* Exported entry point function */
extern void Fcn_FCCCalcTask_1s_3(void);

/* Exported entry point function */
extern void Fcn_HisCapCalcTask_100ms_1(void);

/* Exported entry point function */
extern void Fcn_SOCInitTask_WkUp(void);

/* Exported entry point function */
extern void Fcn_SOHCalcTask_1s_4(void);

/* Exported entry point function */
extern void Fcn_TSOCCalcTask_100ms_3(void);

/* Exported entry point function */
extern void Fcn_TSOCDispCalcTask_100ms_4(void);

/* Real-time Model object */
extern RT_MODEL_SOC_T *const SOC_M;

/*-
 * These blocks were eliminated from the model due to optimizations:
 *
 * Block '<S31>/Scope' : Unused code path elimination
 * Block '<S47>/Scope' : Unused code path elimination
 * Block '<S48>/Scope' : Unused code path elimination
 * Block '<S48>/Scope1' : Unused code path elimination
 * Block '<S48>/Scope2' : Unused code path elimination
 * Block '<S44>/Scope' : Unused code path elimination
 * Block '<S41>/Scope' : Unused code path elimination
 * Block '<S41>/Scope1' : Unused code path elimination
 * Block '<S41>/Scope2' : Unused code path elimination
 * Block '<S55>/Data Type Duplicate' : Unused code path elimination
 * Block '<S55>/Data Type Propagation' : Unused code path elimination
 * Block '<S132>/Scope' : Unused code path elimination
 * Block '<S136>/Scope' : Unused code path elimination
 * Block '<S137>/Data Type Conversion2' : Eliminate redundant data type conversion
 * Block '<S151>/Data Type Conversion2' : Eliminate redundant data type conversion
 */

/*-
 * The generated code includes comments that allow you to trace directly
 * back to the appropriate location in the model.  The basic format
 * is <system>/block_name, where system is the system number (uniquely
 * assigned by Simulink) and block_name is the name of the block.
 *
 * Use the MATLAB hilite_system command to trace the generated code back
 * to the model.  For example,
 *
 * hilite_system('<S3>')    - opens system 3
 * hilite_system('<S3>/Kp') - opens and selects block Kp which resides in S3
 *
 * Here is the system hierarchy for this model
 *
 * '<Root>' : 'SOC'
 * '<S1>'   : 'SOC/BSOCCalc_100ms'
 * '<S2>'   : 'SOC/CycNumCalc_100ms1'
 * '<S3>'   : 'SOC/DataStoreNVM_1s'
 * '<S4>'   : 'SOC/EDVCorrection_100ms'
 * '<S5>'   : 'SOC/FCCCalc_1s'
 * '<S6>'   : 'SOC/HistoryCapacityCalc_100ms'
 * '<S7>'   : 'SOC/Integration_10ms'
 * '<S8>'   : 'SOC/Model Info'
 * '<S9>'   : 'SOC/SOCInitCalc_WkUp1'
 * '<S10>'  : 'SOC/SOHCalc_1s'
 * '<S11>'  : 'SOC/TSOCCalc_100ms'
 * '<S12>'  : 'SOC/TSOCDispCalc_100ms'
 * '<S13>'  : 'SOC/BSOCCalc_100ms/BSOCCalc'
 * '<S14>'  : 'SOC/BSOCCalc_100ms/Schedule'
 * '<S15>'  : 'SOC/BSOCCalc_100ms/BSOCCalc/BSOCCalc'
 * '<S16>'  : 'SOC/BSOCCalc_100ms/BSOCCalc/BSOCCalc/BSOCIncrement'
 * '<S17>'  : 'SOC/BSOCCalc_100ms/BSOCCalc/BSOCCalc/BSOCIntegrationCalc'
 * '<S18>'  : 'SOC/BSOCCalc_100ms/BSOCCalc/BSOCCalc/UnitTrans'
 * '<S19>'  : 'SOC/BSOCCalc_100ms/BSOCCalc/BSOCCalc/UnitTrans1'
 * '<S20>'  : 'SOC/BSOCCalc_100ms/BSOCCalc/BSOCCalc/BSOCIncrement/Compare To Constant1'
 * '<S21>'  : 'SOC/BSOCCalc_100ms/BSOCCalc/BSOCCalc/BSOCIntegrationCalc/Fcn_BSOCCalcTsoc'
 * '<S22>'  : 'SOC/BSOCCalc_100ms/BSOCCalc/BSOCCalc/BSOCIntegrationCalc/Fcn_HLBSOCCalcPackBSOC'
 * '<S23>'  : 'SOC/BSOCCalc_100ms/BSOCCalc/BSOCCalc/BSOCIntegrationCalc/Fcn_OCVGetBSOC'
 * '<S24>'  : 'SOC/BSOCCalc_100ms/BSOCCalc/BSOCCalc/BSOCIntegrationCalc/Fcn_BSOCCalcTsoc/BSOCCalcTSOC'
 * '<S25>'  : 'SOC/BSOCCalc_100ms/BSOCCalc/BSOCCalc/BSOCIntegrationCalc/Fcn_BSOCCalcTsoc/BSOCCalcTSOC/BSOCCalcTSOC'
 * '<S26>'  : 'SOC/BSOCCalc_100ms/BSOCCalc/BSOCCalc/BSOCIntegrationCalc/Fcn_BSOCCalcTsoc/BSOCCalcTSOC/DisChgCapacity02CT25_LUT'
 * '<S27>'  : 'SOC/BSOCCalc_100ms/BSOCCalc/BSOCCalc/BSOCIntegrationCalc/Fcn_BSOCCalcTsoc/BSOCCalcTSOC/DisChgCapacity02C_LUT'
 * '<S28>'  : 'SOC/BSOCCalc_100ms/BSOCCalc/BSOCCalc/BSOCIntegrationCalc/Fcn_HLBSOCCalcPackBSOC/CellSOCFusion'
 * '<S29>'  : 'SOC/CycNumCalc_100ms1/CycNumCalc'
 * '<S30>'  : 'SOC/CycNumCalc_100ms1/Schedule'
 * '<S31>'  : 'SOC/CycNumCalc_100ms1/CycNumCalc/CycNumCalc'
 * '<S32>'  : 'SOC/CycNumCalc_100ms1/CycNumCalc/CycNumCalc/CycNumCalc'
 * '<S33>'  : 'SOC/CycNumCalc_100ms1/CycNumCalc/CycNumCalc/TSOCIncrement'
 * '<S34>'  : 'SOC/CycNumCalc_100ms1/CycNumCalc/CycNumCalc/TSOCIncrement/Compare To Constant1'
 * '<S35>'  : 'SOC/DataStoreNVM_1s/ResTimeCalc'
 * '<S36>'  : 'SOC/DataStoreNVM_1s/Schedule'
 * '<S37>'  : 'SOC/DataStoreNVM_1s/ResTimeCalc/DataStoreNVM'
 * '<S38>'  : 'SOC/EDVCorrection_100ms/EDVCorrection'
 * '<S39>'  : 'SOC/EDVCorrection_100ms/Schedule'
 * '<S40>'  : 'SOC/EDVCorrection_100ms/EDVCorrection/EDVCorrection'
 * '<S41>'  : 'SOC/EDVCorrection_100ms/EDVCorrection/EDVCorrection/EDVCorrection'
 * '<S42>'  : 'SOC/EDVCorrection_100ms/EDVCorrection/EDVCorrection/EDVCorrection/CellCVFusion'
 * '<S43>'  : 'SOC/EDVCorrection_100ms/EDVCorrection/EDVCorrection/EDVCorrection/EDVCorrection'
 * '<S44>'  : 'SOC/EDVCorrection_100ms/EDVCorrection/EDVCorrection/EDVCorrection/LUT_EDV_threshold'
 * '<S45>'  : 'SOC/EDVCorrection_100ms/EDVCorrection/EDVCorrection/EDVCorrection/EDVCorrection/EndOfCharge.Fcn_OCV2SOC'
 * '<S46>'  : 'SOC/EDVCorrection_100ms/EDVCorrection/EDVCorrection/EDVCorrection/EDVCorrection/EndOfCharge.Fcn_delta2rate'
 * '<S47>'  : 'SOC/EDVCorrection_100ms/EDVCorrection/EDVCorrection/EDVCorrection/EDVCorrection/Fcn_Calc_IntgRate'
 * '<S48>'  : 'SOC/EDVCorrection_100ms/EDVCorrection/EDVCorrection/EDVCorrection/EDVCorrection/Fcn_EDV_LUT'
 * '<S49>'  : 'SOC/FCCCalc_1s/FCCCalc'
 * '<S50>'  : 'SOC/FCCCalc_1s/Schedule'
 * '<S51>'  : 'SOC/FCCCalc_1s/FCCCalc/FCCCalc'
 * '<S52>'  : 'SOC/FCCCalc_1s/FCCCalc/FCCCalc/Fcn_T25FCCCalc'
 * '<S53>'  : 'SOC/FCCCalc_1s/FCCCalc/FCCCalc/Fcn_T25FCCCalc/DisChgCapacity02CT25_LUT'
 * '<S54>'  : 'SOC/FCCCalc_1s/FCCCalc/FCCCalc/Fcn_T25FCCCalc/DisChgCapacity02C_LUT'
 * '<S55>'  : 'SOC/FCCCalc_1s/FCCCalc/FCCCalc/Fcn_T25FCCCalc/Saturation Dynamic'
 * '<S56>'  : 'SOC/HistoryCapacityCalc_100ms/HisSumCapCalc'
 * '<S57>'  : 'SOC/HistoryCapacityCalc_100ms/Schedule'
 * '<S58>'  : 'SOC/HistoryCapacityCalc_100ms/HisSumCapCalc/HisSumCapIntg'
 * '<S59>'  : 'SOC/HistoryCapacityCalc_100ms/HisSumCapCalc/HisSumCapIntg/ChgCapIncrement'
 * '<S60>'  : 'SOC/HistoryCapacityCalc_100ms/HisSumCapCalc/HisSumCapIntg/DisChgCapIncrement'
 * '<S61>'  : 'SOC/HistoryCapacityCalc_100ms/HisSumCapCalc/HisSumCapIntg/PackHistoyChgCapacityCalc'
 * '<S62>'  : 'SOC/HistoryCapacityCalc_100ms/HisSumCapCalc/HisSumCapIntg/PackHistoyDisChgCapacityCalc'
 * '<S63>'  : 'SOC/HistoryCapacityCalc_100ms/HisSumCapCalc/HisSumCapIntg/ChgCapIncrement/Compare To Constant1'
 * '<S64>'  : 'SOC/HistoryCapacityCalc_100ms/HisSumCapCalc/HisSumCapIntg/DisChgCapIncrement/Compare To Constant1'
 * '<S65>'  : 'SOC/HistoryCapacityCalc_100ms/HisSumCapCalc/HisSumCapIntg/PackHistoyChgCapacityCalc/Integration'
 * '<S66>'  : 'SOC/HistoryCapacityCalc_100ms/HisSumCapCalc/HisSumCapIntg/PackHistoyDisChgCapacityCalc/Integration'
 * '<S67>'  : 'SOC/Integration_10ms/Ah_Integration'
 * '<S68>'  : 'SOC/Integration_10ms/Schedule'
 * '<S69>'  : 'SOC/Integration_10ms/Ah_Integration/BSOCIntegration'
 * '<S70>'  : 'SOC/Integration_10ms/Ah_Integration/BSOCIntegration/Calc_IntgBSOC'
 * '<S71>'  : 'SOC/Integration_10ms/Ah_Integration/BSOCIntegration/Capacity_Integration'
 * '<S72>'  : 'SOC/Integration_10ms/Ah_Integration/BSOCIntegration/CurrentSensor'
 * '<S73>'  : 'SOC/Integration_10ms/Ah_Integration/BSOCIntegration/PackCurrent2CellCurrent'
 * '<S74>'  : 'SOC/Integration_10ms/Ah_Integration/BSOCIntegration/Calc_IntgBSOC/Calc_IntgBSOC'
 * '<S75>'  : 'SOC/Integration_10ms/Ah_Integration/BSOCIntegration/Calc_IntgBSOC/IntegrationSum'
 * '<S76>'  : 'SOC/Integration_10ms/Ah_Integration/BSOCIntegration/Calc_IntgBSOC/Integration_Unit_Transition'
 * '<S77>'  : 'SOC/Integration_10ms/Ah_Integration/BSOCIntegration/Calc_IntgBSOC/IntegrationSum/Compare To Constant'
 * '<S78>'  : 'SOC/Integration_10ms/Ah_Integration/BSOCIntegration/Calc_IntgBSOC/IntegrationSum/Compare To Constant1'
 * '<S79>'  : 'SOC/Integration_10ms/Ah_Integration/BSOCIntegration/Calc_IntgBSOC/Integration_Unit_Transition/Compare To Constant'
 * '<S80>'  : 'SOC/Integration_10ms/Ah_Integration/BSOCIntegration/Calc_IntgBSOC/Integration_Unit_Transition/Compare To Constant1'
 * '<S81>'  : 'SOC/Integration_10ms/Ah_Integration/BSOCIntegration/Capacity_Integration/IntegrationSum'
 * '<S82>'  : 'SOC/Integration_10ms/Ah_Integration/BSOCIntegration/Capacity_Integration/IntegrationSum1'
 * '<S83>'  : 'SOC/Integration_10ms/Ah_Integration/BSOCIntegration/Capacity_Integration/Integration_Unit_Transition'
 * '<S84>'  : 'SOC/Integration_10ms/Ah_Integration/BSOCIntegration/Capacity_Integration/Integration_Unit_Transition1'
 * '<S85>'  : 'SOC/Integration_10ms/Ah_Integration/BSOCIntegration/Capacity_Integration/IntegrationSum/Compare To Constant1'
 * '<S86>'  : 'SOC/Integration_10ms/Ah_Integration/BSOCIntegration/Capacity_Integration/IntegrationSum1/Compare To Constant1'
 * '<S87>'  : 'SOC/Integration_10ms/Ah_Integration/BSOCIntegration/Capacity_Integration/Integration_Unit_Transition/Compare To Constant1'
 * '<S88>'  : 'SOC/Integration_10ms/Ah_Integration/BSOCIntegration/Capacity_Integration/Integration_Unit_Transition1/Compare To Constant1'
 * '<S89>'  : 'SOC/SOCInitCalc_WkUp1/GetNVMInitValue'
 * '<S90>'  : 'SOC/SOCInitCalc_WkUp1/SOCInitCalc'
 * '<S91>'  : 'SOC/SOCInitCalc_WkUp1/Schedule'
 * '<S92>'  : 'SOC/SOCInitCalc_WkUp1/GetNVMInitValue/HisCycNumInit1'
 * '<S93>'  : 'SOC/SOCInitCalc_WkUp1/GetNVMInitValue/HisSumCapInit'
 * '<S94>'  : 'SOC/SOCInitCalc_WkUp1/GetNVMInitValue/SOHInit'
 * '<S95>'  : 'SOC/SOCInitCalc_WkUp1/SOCInitCalc/BSOCInit_wkup'
 * '<S96>'  : 'SOC/SOCInitCalc_WkUp1/SOCInitCalc/BSOCInit_wkup/Fcn_BSOCCalcTsoc'
 * '<S97>'  : 'SOC/SOCInitCalc_WkUp1/SOCInitCalc/BSOCInit_wkup/Fcn_HLBSOCCalcPackBSOC'
 * '<S98>'  : 'SOC/SOCInitCalc_WkUp1/SOCInitCalc/BSOCInit_wkup/Fcn_OCVGetBSOC'
 * '<S99>'  : 'SOC/SOCInitCalc_WkUp1/SOCInitCalc/BSOCInit_wkup/Fcn_TSOCSaturation'
 * '<S100>' : 'SOC/SOCInitCalc_WkUp1/SOCInitCalc/BSOCInit_wkup/Fcn_BSOCCalcTsoc/BSOCCalcTSOC'
 * '<S101>' : 'SOC/SOCInitCalc_WkUp1/SOCInitCalc/BSOCInit_wkup/Fcn_BSOCCalcTsoc/BSOCCalcTSOC/BSOCCalcTSOC'
 * '<S102>' : 'SOC/SOCInitCalc_WkUp1/SOCInitCalc/BSOCInit_wkup/Fcn_BSOCCalcTsoc/BSOCCalcTSOC/DisChgCapacity02CT25_LUT'
 * '<S103>' : 'SOC/SOCInitCalc_WkUp1/SOCInitCalc/BSOCInit_wkup/Fcn_BSOCCalcTsoc/BSOCCalcTSOC/DisChgCapacity02C_LUT'
 * '<S104>' : 'SOC/SOCInitCalc_WkUp1/SOCInitCalc/BSOCInit_wkup/Fcn_HLBSOCCalcPackBSOC/CellSOCFusion'
 * '<S105>' : 'SOC/SOHCalc_1s/SOHCalc'
 * '<S106>' : 'SOC/SOHCalc_1s/Schedule'
 * '<S107>' : 'SOC/SOHCalc_1s/SOHCalc/SOHCalc'
 * '<S108>' : 'SOC/SOHCalc_1s/SOHCalc/SOHCalc/CalcPackSOH'
 * '<S109>' : 'SOC/SOHCalc_1s/SOHCalc/SOHCalc/FCC_disp_calc'
 * '<S110>' : 'SOC/SOHCalc_1s/SOHCalc/SOHCalc/RatedCapacity'
 * '<S111>' : 'SOC/SOHCalc_1s/SOHCalc/SOHCalc/SOHCycCalc'
 * '<S112>' : 'SOC/SOHCalc_1s/SOHCalc/SOHCalc/SOHFCC_CoefficientCalc'
 * '<S113>' : 'SOC/SOHCalc_1s/SOHCalc/SOHCalc/SOH_FCC_Calc'
 * '<S114>' : 'SOC/SOHCalc_1s/SOHCalc/SOHCalc/CalcPackSOH/PackSOHCalc'
 * '<S115>' : 'SOC/SOHCalc_1s/SOHCalc/SOHCalc/CalcPackSOH/dispcalc1'
 * '<S116>' : 'SOC/SOHCalc_1s/SOHCalc/SOHCalc/SOHCycCalc/CycNum_FccLast'
 * '<S117>' : 'SOC/TSOCCalc_100ms/BSOCCalcTSOC'
 * '<S118>' : 'SOC/TSOCCalc_100ms/Schedule'
 * '<S119>' : 'SOC/TSOCCalc_100ms/BSOCCalcTSOC/TSOCCalc'
 * '<S120>' : 'SOC/TSOCCalc_100ms/BSOCCalcTSOC/TSOCCalc/DisChgCapacity02CT25_LUT'
 * '<S121>' : 'SOC/TSOCCalc_100ms/BSOCCalcTSOC/TSOCCalc/DisChgCapacity02C_LUT'
 * '<S122>' : 'SOC/TSOCCalc_100ms/BSOCCalcTSOC/TSOCCalc/TSOCCalc'
 * '<S123>' : 'SOC/TSOCDispCalc_100ms/Schedule'
 * '<S124>' : 'SOC/TSOCDispCalc_100ms/TSOCDispCalc'
 * '<S125>' : 'SOC/TSOCDispCalc_100ms/TSOCDispCalc/TSOCDispCalc1'
 * '<S126>' : 'SOC/TSOCDispCalc_100ms/TSOCDispCalc/TSOCDispCalc1/TSOC_disp_Calc'
 * '<S127>' : 'SOC/TSOCDispCalc_100ms/TSOCDispCalc/TSOCDispCalc1/TSOC_disp_Calc/BSOCIncrement'
 * '<S128>' : 'SOC/TSOCDispCalc_100ms/TSOCDispCalc/TSOCDispCalc1/TSOC_disp_Calc/TSOCDispCalc'
 * '<S129>' : 'SOC/TSOCDispCalc_100ms/TSOCDispCalc/TSOCDispCalc1/TSOC_disp_Calc/BSOCIncrement/Compare To Constant1'
 * '<S130>' : 'SOC/TSOCDispCalc_100ms/TSOCDispCalc/TSOCDispCalc1/TSOC_disp_Calc/TSOCDispCalc/Fcn_TSOC_dispfollow'
 * '<S131>' : 'SOC/TSOCDispCalc_100ms/TSOCDispCalc/TSOCDispCalc1/TSOC_disp_Calc/TSOCDispCalc/Fcn_TSOC_dispfollow/TSOC_disp_follow2'
 * '<S132>' : 'SOC/TSOCDispCalc_100ms/TSOCDispCalc/TSOCDispCalc1/TSOC_disp_Calc/TSOCDispCalc/Fcn_TSOC_dispfollow/TSOC_disp_follow2/NegativeCurUSOC_dispCatchUSOC'
 * '<S133>' : 'SOC/TSOCDispCalc_100ms/TSOCDispCalc/TSOCDispCalc1/TSOC_disp_Calc/TSOCDispCalc/Fcn_TSOC_dispfollow/TSOC_disp_follow2/PositiveCurUSOC_dispCatchUSOC1'
 * '<S134>' : 'SOC/TSOCDispCalc_100ms/TSOCDispCalc/TSOCDispCalc1/TSOC_disp_Calc/TSOCDispCalc/Fcn_TSOC_dispfollow/TSOC_disp_follow2/Subsystem'
 * '<S135>' : 'SOC/TSOCDispCalc_100ms/TSOCDispCalc/TSOCDispCalc1/TSOC_disp_Calc/TSOCDispCalc/Fcn_TSOC_dispfollow/TSOC_disp_follow2/Subsystem1'
 * '<S136>' : 'SOC/TSOCDispCalc_100ms/TSOCDispCalc/TSOCDispCalc1/TSOC_disp_Calc/TSOCDispCalc/Fcn_TSOC_dispfollow/TSOC_disp_follow2/USOC_dispWaitUSOC'
 * '<S137>' : 'SOC/TSOCDispCalc_100ms/TSOCDispCalc/TSOCDispCalc1/TSOC_disp_Calc/TSOCDispCalc/Fcn_TSOC_dispfollow/TSOC_disp_follow2/NegativeCurUSOC_dispCatchUSOC/Calc_USOC_disp'
 * '<S138>' : 'SOC/TSOCDispCalc_100ms/TSOCDispCalc/TSOCDispCalc1/TSOC_disp_Calc/TSOCDispCalc/Fcn_TSOC_dispfollow/TSOC_disp_follow2/NegativeCurUSOC_dispCatchUSOC/IfActionSubsystem'
 * '<S139>' : 'SOC/TSOCDispCalc_100ms/TSOCDispCalc/TSOCDispCalc1/TSOC_disp_Calc/TSOCDispCalc/Fcn_TSOC_dispfollow/TSOC_disp_follow2/NegativeCurUSOC_dispCatchUSOC/IfActionSubsystem1'
 * '<S140>' : 'SOC/TSOCDispCalc_100ms/TSOCDispCalc/TSOCDispCalc1/TSOC_disp_Calc/TSOCDispCalc/Fcn_TSOC_dispfollow/TSOC_disp_follow2/NegativeCurUSOC_dispCatchUSOC/IfActionSubsystem2'
 * '<S141>' : 'SOC/TSOCDispCalc_100ms/TSOCDispCalc/TSOCDispCalc1/TSOC_disp_Calc/TSOCDispCalc/Fcn_TSOC_dispfollow/TSOC_disp_follow2/NegativeCurUSOC_dispCatchUSOC/IfActionSubsystem3'
 * '<S142>' : 'SOC/TSOCDispCalc_100ms/TSOCDispCalc/TSOCDispCalc1/TSOC_disp_Calc/TSOCDispCalc/Fcn_TSOC_dispfollow/TSOC_disp_follow2/NegativeCurUSOC_dispCatchUSOC/IfActionSubsystem4'
 * '<S143>' : 'SOC/TSOCDispCalc_100ms/TSOCDispCalc/TSOCDispCalc1/TSOC_disp_Calc/TSOCDispCalc/Fcn_TSOC_dispfollow/TSOC_disp_follow2/NegativeCurUSOC_dispCatchUSOC/Subsystem'
 * '<S144>' : 'SOC/TSOCDispCalc_100ms/TSOCDispCalc/TSOCDispCalc1/TSOC_disp_Calc/TSOCDispCalc/Fcn_TSOC_dispfollow/TSOC_disp_follow2/NegativeCurUSOC_dispCatchUSOC/Calc_USOC_disp/Sat_100'
 * '<S145>' : 'SOC/TSOCDispCalc_100ms/TSOCDispCalc/TSOCDispCalc1/TSOC_disp_Calc/TSOCDispCalc/Fcn_TSOC_dispfollow/TSOC_disp_follow2/PositiveCurUSOC_dispCatchUSOC1/IfActionSubsystem'
 * '<S146>' : 'SOC/TSOCDispCalc_100ms/TSOCDispCalc/TSOCDispCalc1/TSOC_disp_Calc/TSOCDispCalc/Fcn_TSOC_dispfollow/TSOC_disp_follow2/PositiveCurUSOC_dispCatchUSOC1/IfActionSubsystem1'
 * '<S147>' : 'SOC/TSOCDispCalc_100ms/TSOCDispCalc/TSOCDispCalc1/TSOC_disp_Calc/TSOCDispCalc/Fcn_TSOC_dispfollow/TSOC_disp_follow2/PositiveCurUSOC_dispCatchUSOC1/IfActionSubsystem2'
 * '<S148>' : 'SOC/TSOCDispCalc_100ms/TSOCDispCalc/TSOCDispCalc1/TSOC_disp_Calc/TSOCDispCalc/Fcn_TSOC_dispfollow/TSOC_disp_follow2/PositiveCurUSOC_dispCatchUSOC1/IfActionSubsystem3'
 * '<S149>' : 'SOC/TSOCDispCalc_100ms/TSOCDispCalc/TSOCDispCalc1/TSOC_disp_Calc/TSOCDispCalc/Fcn_TSOC_dispfollow/TSOC_disp_follow2/PositiveCurUSOC_dispCatchUSOC1/Sat_9940'
 * '<S150>' : 'SOC/TSOCDispCalc_100ms/TSOCDispCalc/TSOCDispCalc1/TSOC_disp_Calc/TSOCDispCalc/Fcn_TSOC_dispfollow/TSOC_disp_follow2/PositiveCurUSOC_dispCatchUSOC1/Subsystem'
 * '<S151>' : 'SOC/TSOCDispCalc_100ms/TSOCDispCalc/TSOCDispCalc1/TSOC_disp_Calc/TSOCDispCalc/Fcn_TSOC_dispfollow/TSOC_disp_follow2/USOC_dispWaitUSOC/CalcUSOC_disp'
 * '<S152>' : 'SOC/TSOCDispCalc_100ms/TSOCDispCalc/TSOCDispCalc1/TSOC_disp_Calc/TSOCDispCalc/Fcn_TSOC_dispfollow/TSOC_disp_follow2/USOC_dispWaitUSOC/Subsystem'
 * '<S153>' : 'SOC/TSOCDispCalc_100ms/TSOCDispCalc/TSOCDispCalc1/TSOC_disp_Calc/TSOCDispCalc/Fcn_TSOC_dispfollow/TSOC_disp_follow2/USOC_dispWaitUSOC/CalcUSOC_disp/Sat_100'
 * '<S154>' : 'SOC/TSOCDispCalc_100ms/TSOCDispCalc/TSOCDispCalc1/TSOC_disp_Calc/TSOCDispCalc/Fcn_TSOC_dispfollow/TSOC_disp_follow2/USOC_dispWaitUSOC/Subsystem/Compare To Zero'
 */
#endif                                 /* SOC_h_ */

/*
 * File trailer for generated code.
 *
 * [EOF]
 */
