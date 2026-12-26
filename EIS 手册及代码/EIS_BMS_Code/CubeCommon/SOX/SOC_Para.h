/*
 * File: rtmodel.h
 *
 * Code generated for Simulink model 'rateSoc_itfOp'.
 *
 * Model version                  : 1.03-LS
 * Simulink Coder version         : 23.2 (R2023b) 01-Aug-2023
 * C/C++ source code generated on : Fri Jun 20 09:11:40 2025
 *
 * Target selection: ert.tlc
 * Embedded hardware selection: ARM Compatible->ARM Cortex
 * Code generation objectives: Unspecified
 * Validation result: Not run
 */

#ifndef SOC_PARA_h_
#define SOC_PARA_h_
#include "rtwtypes.h"

typedef struct
{  
    uint16_T Fedv_All_EDV[648];
    int16_T Fedv_All_SOC[27];
    int32_T Fedv_All_Cur[4];
    int16_T Fedv_All_Tem[6];
}tab_SOC_Cur_Tem_EDV;

typedef struct
{  
    uint8_T Frat_2_Rate[48];
    int32_T Frat_2_Tem[4];
    int32_T Frat_2_Delta_EDV[12];
}tab_Tem_DeltaV_Rate;

typedef struct
{  
    uint16_T Fedv_30_EDV[24];
    int16_T Fedv_All_Tem[6];
    int32_T Fedv_All_Cur[4];
}tab_30_Cur_Tem_EDV;

typedef struct
{  
    int16_T Focv_BSOC[22];
    int16_T Focv_OCV[22];
}tab_OCV_BSOC;

typedef struct
{  
    uint16_T Fmdl_SOHAged[10];
    uint32_T Fmdl_cirNum[10];
}tab_Cyc_SOH;

typedef struct
{  
    uint8_T Frat_1_Rate[25];
    int32_T Frat_1_Cur[5];
    int16_T Frat_1_Tem[5];
}tab_Cur_Tem_Ratethr;

typedef struct
{  
    int32_T Fcap_Cap[7];
    int16_T Fcap_Tem[7];
}tab_Tem_Cap;

typedef struct{
  int16_T Fmdl_EDV_Cur_Thr;            /* Referenced by: '<S41>/Constant1' */

  /* EDV Calibrated Current Threshold */
  int16_T Fmdl_EDV_Temp_Thr;           /* Referenced by: '<S41>/Constant' */

  /* EDV Calibrated Temperature Threshold */
  int16_T Fmdl_FCC_Temp_Thr;           /* Referenced by: '<S49>/Constant' */

  /* FCC Learning Temperature Threshold */
  uint16_T DEF_AH_INTEGRATION_STEPTIME;/* Referenced by:*/

  /* 安时积分模块的时间步长 */
  uint16_T DEF_CELLSMALLCURRENT_LIMIT;
                                /* Referenced by: '<S15>/BSOCIntegrationCalc' */

  /* 小电流一级限制 单位：mA */
  uint16_T DEF_CELLSMALLCURRENT_LV2_LIMIT;
                                /* Referenced by: '<S15>/BSOCIntegrationCalc' */

  /* 小电流二级限制 单位：mA */
  uint16_T DEF_U16_DOD;                /* Referenced by:
                                        * '<S97>/CellSOCFusion'
                                        * '<S123>/Constant1'
                                        * '<S123>/Constant7'
                                        * '<S22>/CellSOCFusion'
                                        * '<S101>/Constant1'
                                        * '<S101>/Constant7'
                                        * '<S25>/Constant1'
                                        * '<S25>/Constant7'
                                        */

  /* 电池包最大允许放电深度（放电区间） */
  uint32_T DEF_U32_INVALIDVALUE;       /* Referenced by: '<S49>/FCCCalc' */

  /* uint32类型数据的无效值 */
  uint32_T Fcap_25D_Cap;               /* Referenced by:
                                        * '<S110>/DisChgCapacity_02CT25'
                                        * '<S121>/Constant'
                                        * '<S53>/Constant'
                                        * '<S74>/DisChgCapacity_T25R02'
                                        * '<S102>/Constant'
                                        * '<S26>/Constant'
                                        */

  /* 常温下容量，单位mAh */
  uint8_T DEF_ACTIVE;                  /* Referenced by:
                                        * '<S35>/DataStoreNVM'
                                        * '<S49>/FCCCalc'
                                        * '<S89>/HisCycNumInit1'
                                        * '<S89>/HisSumCapInit'
                                        * '<S89>/SOHInit'
                                        * '<S15>/BSOCIntegrationCalc'
                                        * '<S107>/SOHFCC_CoefficientCalc'
                                        * '<S107>/SOH_FCC_Calc'
                                        * '<S111>/CycNum_FccLast'
                                        * '<S127>/TSOCDispCalc'
                                        */

  /* 真 */
  uint8_T DEF_CELL_NUM_PARALLEL;       /* Referenced by:
                                        * '<S52>/Constant2'
                                        * '<S52>/Constant3'
                                        * '<S73>/Constant1'
                                        * '<S110>/Constant'
                                        * '<S74>/Constant'
                                        */

  /* 电芯并联数量 */
  uint8_T DEF_NO_ACTIVE;               /* Referenced by:
                                        * '<S35>/DataStoreNVM'
                                        * '<S49>/FCCCalc'
                                        * '<S90>/BSOCInit_wkup'
                                        * '<S15>/BSOCIntegrationCalc'
                                        * '<S107>/SOH_FCC_Calc'
                                        * '<S127>/TSOCDispCalc'
                                        */

  /* 假 */
  
  uint32_T Fcap_40D_Cap;                 /*40D容量参数*/
}constantPara_type;



extern tab_SOC_Cur_Tem_EDV Tab_SOC_Cur_Tem_EDV;
extern tab_Tem_DeltaV_Rate Tab_Tem_DeltaV_Rate;
extern tab_30_Cur_Tem_EDV Tab_30_Cur_Tem_EDV;
extern tab_OCV_BSOC Tab_OCV_BSOC;
extern tab_Cyc_SOH Tab_Cyc_SOH;
extern tab_Cur_Tem_Ratethr Tab_Cur_Tem_Ratethr;
extern tab_Tem_Cap Tab_Tem_Cap;
extern constantPara_type constantPara;



extern const tab_SOC_Cur_Tem_EDV Tab_SOC_Cur_Tem_EDV_Backup;
extern const tab_Tem_DeltaV_Rate Tab_Tem_DeltaV_Rate_Backup;
extern const tab_30_Cur_Tem_EDV Tab_30_Cur_Tem_EDV_Backup;
extern const tab_OCV_BSOC Tab_OCV_BSOC_Backup;
extern const tab_Cyc_SOH Tab_Cyc_SOH_Backup;
extern const tab_Cur_Tem_Ratethr Tab_Cur_Tem_Ratethr_Backup;
extern const tab_Tem_Cap Tab_Tem_Cap_Backup;
extern const constantPara_type constantPara_Backup;


#endif                                 /* RTW_HEADER_rtmodel_h_ */

/*
 * File trailer for generated code.
 *
 * [EOF]
 */
