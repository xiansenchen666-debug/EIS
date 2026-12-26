/*
 * File: SOC.c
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

#include "SOC.h"
#include "rtwtypes.h"
#include "SOC_Para.h"
#include "SOC_Interface.h"

/*
 * Check that imported macros with storage class "ImportedDefine" are defined
 */
#ifndef DEF_CELL_VH_THR
#error The value of parameter "DEF_CELL_VH_THR" is not defined
#endif

#ifndef DEF_CELL_VL_THR
#error The value of parameter "DEF_CELL_VL_THR" is not defined
#endif

/* Named constants for Chart: '<S15>/BSOCIntegrationCalc' */
#define SOC_IN_Correct                 ((uint8_T)1U)
#define SOC_IN_Init                    ((uint8_T)2U)
#define SOC_IN_Integration             ((uint8_T)3U)
#define SOC_IN_NO_ACTIVE_CHILD         ((uint8_T)0U)
#define SOC_IN_SmallCurrentCorrection  ((uint8_T)4U)

/* Named constants for Chart: '<S31>/CycNumCalc' */
#define SOC_IN_CycNumCalc              ((uint8_T)1U)

/* Named constants for Chart: '<S35>/DataStoreNVM' */
#define SOC_IN_CycleSave               ((uint8_T)1U)

/* Named constants for Chart: '<S41>/EDVCorrection' */
#define SOC_IN_EDVCorrection           ((uint8_T)1U)
#define SOC_IN_EndOfCharge             ((uint8_T)2U)
#define SOC_IN_WaitCorrection          ((uint8_T)3U)

/* Named constants for Chart: '<S49>/FCCCalc' */
#define SOC_IN_FccCalc                 ((uint8_T)1U)
#define SOC_IN_Idle                    ((uint8_T)2U)
#define SOC_IN_WaitFccCalc             ((uint8_T)3U)

/* Named constants for Chart: '<S61>/Integration' */
#define SOC_IN_Init_f                  ((uint8_T)1U)
#define SOC_IN_Integration_b           ((uint8_T)2U)

/* Named constants for Chart: '<S111>/CycNum_FccLast' */
#define SOC_IN_CycNum_FccLast          ((uint8_T)1U)

/* Named constants for Chart: '<S107>/SOHFCC_CoefficientCalc' */
#define SOC_IN_CalcSOH_FCC_coef        ((uint8_T)1U)

/* Named constants for Chart: '<S107>/SOH_FCC_Calc' */
#define SOC_IN_CalcSOH_FCC             ((uint8_T)1U)
#define SOC_IN_UpdateFCC               ((uint8_T)3U)
#define SOC_IN_WaitFCCUpdate           ((uint8_T)4U)

/* Named constants for Chart: '<S126>/TSOCDispCalc' */
#define SOC_IN_DisplayFollow           ((uint8_T)1U)
#define SOC_IN_EndChargeCorrection     ((uint8_T)2U)
#define SOC_IN_EndDischargeCorrection  ((uint8_T)3U)
#define SOC_IN_Init_i                  ((uint8_T)4U)
#define SOC_IN_SmallCurrentCorrection_h ((uint8_T)5U)
#define SOC_IN_waitOut                 ((uint8_T)6U)
#ifndef UCHAR_MAX
#include <limits.h>
#endif

#if ( UCHAR_MAX != (0xFFU) ) || ( SCHAR_MAX != (0x7F) )
#error Code was generated for compiler with different sized uchar/char. \
Consider adjusting Test hardware word size settings on the \
Hardware Implementation pane to match your compiler word sizes as \
defined in limits.h of the compiler. Alternatively, you can \
select the Test hardware is the same as production hardware option and \
select the Enable portable word sizes option on the Code Generation > \
Verification pane for ERT based targets, which will disable the \
preprocessor word size checks.
#endif

#if ( USHRT_MAX != (0xFFFFU) ) || ( SHRT_MAX != (0x7FFF) )
#error Code was generated for compiler with different sized ushort/short. \
Consider adjusting Test hardware word size settings on the \
Hardware Implementation pane to match your compiler word sizes as \
defined in limits.h of the compiler. Alternatively, you can \
select the Test hardware is the same as production hardware option and \
select the Enable portable word sizes option on the Code Generation > \
Verification pane for ERT based targets, which will disable the \
preprocessor word size checks.
#endif

#if ( UINT_MAX != (0xFFFFFFFFU) ) || ( INT_MAX != (0x7FFFFFFF) )
#error Code was generated for compiler with different sized uint/int. \
Consider adjusting Test hardware word size settings on the \
Hardware Implementation pane to match your compiler word sizes as \
defined in limits.h of the compiler. Alternatively, you can \
select the Test hardware is the same as production hardware option and \
select the Enable portable word sizes option on the Code Generation > \
Verification pane for ERT based targets, which will disable the \
preprocessor word size checks.
#endif

#if ( ULONG_MAX != (0xFFFFFFFFU) ) || ( LONG_MAX != (0x7FFFFFFF) )
#error Code was generated for compiler with different sized ulong/long. \
Consider adjusting Test hardware word size settings on the \
Hardware Implementation pane to match your compiler word sizes as \
defined in limits.h of the compiler. Alternatively, you can \
select the Test hardware is the same as production hardware option and \
select the Enable portable word sizes option on the Code Generation > \
Verification pane for ERT based targets, which will disable the \
preprocessor word size checks.
#endif

/* Invariant block signals (default storage) */
const ConstB_SOC_T SOC_ConstB = {
  60U                                  /* '<S115>/Add6' */
};

/* Constant parameters (default storage) */
const ConstP_SOC_T SOC_ConstP = {
  /* Computed Parameter: nDLookupTable_bp01Data
   * Referenced by: '<S45>/n-D Lookup Table'
   */
  { 3986, 4008, 4030, 4052, 4075, 4099, 4124, 4142, 4158, 4173, 4191 },

  /* Computed Parameter: tab_SOC_Cur_Tem_EDV_dimSizes
   * Referenced by: '<S48>/tab_SOC_Cur_Tem_EDV'
   */
  { 1U, 27U, 108U },

  /* Computed Parameter: tab_Tem_DeltaV_Rate_maxIndex
   * Referenced by: '<S47>/tab_Tem_DeltaV_Rate'
   */
  { 11U, 3U },

  /* Computed Parameter: tab_Cur_Tem_Ratethr_maxIndex
   * Referenced by: '<S44>/tab_Cur_Tem_Ratethr'
   */
  { 4U, 4U },

  /* Computed Parameter: tab_30_Cur_Tem_EDV_maxIndex
   * Referenced by: '<S44>/tab_30_Cur_Tem_EDV'
   */
  { 5U, 3U },

  /* Computed Parameter: nDLookupTable_bp01Data_l
   * Referenced by: '<S46>/n-D Lookup Table'
   */
  { -100, 0, 100 },

  /* Computed Parameter: nDLookupTable_tableData
   * Referenced by: '<S45>/n-D Lookup Table'
   */
  { 8000U, 8200U, 8400U, 8600U, 8800U, 9000U, 9200U, 9400U, 9600U, 9800U, 10000U
  },

  /* Computed Parameter: nDLookupTable_tableData_n
   * Referenced by: '<S46>/n-D Lookup Table'
   */
  { 1U, 10U, 50U }
};

/* Block signals (default storage) */
B_SOC_T SOC_B;

/* Block states (default storage) */
DW_SOC_T SOC_DW;

/* Real-time model */
static RT_MODEL_SOC_T SOC_M_;
RT_MODEL_SOC_T *const SOC_M = &SOC_M_;
static int16_T look1_iu16bs16lu32n16t_0VE5fSoq(uint16_T u0, const int16_T bp0[],
  const int16_T table[], uint32_T maxIndex);
static uint32_T binsearch_u32s16(int16_T u, const int16_T bp[], uint32_T
  startIndex, uint32_T maxIndex);
static int32_T look1_is16lu32n31ts32D_YGWwucq3(int16_T u0, const int16_T bp0[],
  const int32_T table[], uint32_T maxIndex);
static uint32_T plook_u32s16u32n16_binc_s(int16_T u, const int16_T bp[],
  uint32_T maxIndex, uint32_T *fraction);
static uint32_T plook_u32s32u32n16_binc_s(int32_T u, const int32_T bp[],
  uint32_T maxIndex, uint32_T *fraction);
static uint16_T intrp3d_u16u32u32n16l_se(const uint32_T bpIndex[], const
  uint32_T frac[], const uint16_T table[], const uint32_T stride[]);
static uint32_T binsearch_u32s32(int32_T u, const int32_T bp[], uint32_T
  startIndex, uint32_T maxIndex);
static uint8_T look2_is32lu16n8tu8_binlcse(int32_T u0, int32_T u1, const int32_T
  bp0[], const int32_T bp1[], const uint8_T table[], const uint32_T maxIndex[],
  uint32_T stride);
static uint16_T look2_is16s32lu32n16tu_stXCSt1i(int16_T u0, int32_T u1, const
  int16_T bp0[], const int32_T bp1[], const uint16_T table[], const uint32_T
  maxIndex[], uint32_T stride);
static uint8_T look2_is32s16lu32tu8_binfcae(int32_T u0, int16_T u1, const
  int32_T bp0[], const int16_T bp1[], const uint8_T table[], const uint32_T
  maxIndex[], uint32_T stride);
static uint16_T look1_iu32lu32n16tu16_binlcse(uint32_T u0, const uint32_T bp0[],
  const uint16_T table[], uint32_T maxIndex);
static uint16_T look1_is32lu32n16tu16_binlcse(int32_T u0, const int32_T bp0[],
  const uint16_T table[], uint32_T maxIndex);
static uint8_T look1_is16lu16n8tu8_binlcse(int16_T u0, const int16_T bp0[],
  const uint8_T table[], uint32_T maxIndex);
static uint32_T look1_is16lu32n31ts32D_Nho5tgyx(int16_T u0, const int16_T bp0[],
  const int32_T table[], uint32_T maxIndex);
static int32_T div_s32_sat(int32_T numerator, int32_T denominator);
static int32_T div_nzp_s32_round(int32_T numerator, int32_T denominator);
static int32_T div_s32_round(int32_T numerator, int32_T denominator);
static void mul_wide_s32(int32_T in0, int32_T in1, uint32_T *ptrOutBitsHi,
  uint32_T *ptrOutBitsLo);
static int32_T mul_s32_sat(int32_T a, int32_T b);
static uint32_T div_nzp_u32_round(uint32_T numerator, uint32_T denominator);
static void mul_wide_u32(uint32_T in0, uint32_T in1, uint32_T *ptrOutBitsHi,
  uint32_T *ptrOutBitsLo);
static uint32_T mul_u32_sat(uint32_T a, uint32_T b);
static int32_T div_nde_s32_floor(int32_T numerator, int32_T denominator);
static uint32_T div_u32_round(uint32_T numerator, uint32_T denominator);
static int32_T div_s32(int32_T numerator, int32_T denominator);
static uint32_T mul_u32_loSR(uint32_T a, uint32_T b, uint32_T aShift);
static uint32_T div_nzp_repeat_u32(uint32_T numerator, uint32_T denominator,
  uint32_T nRepeatSub);
static void SOC_Fcn_HLBSOCCalcPackBSOC_Init(int16_T *rty_S16_pack_bsoc);
static void SOC_Fcn_HLBSOCCalcPackBSOC(int16_T rtu_S16_bsoc_max, int16_T
  rtu_S16_bsoc_min, int16_T *rty_S16_pack_bsoc);
static int16_T SOC_Fcn_OCVGetBSOC(uint16_T rtu_U16_OCV_mV);
static int32_T SOC_DisChgCapacity02C_LUT(int16_T rtu_S16_CellMinTemp_degc);
static uint16_T SOC_Fcn_EDV_LUT(int16_T rtu_S16_pack_tsoc, int32_T
  rtu_S32_cell_current, int16_T rtu_S16_temp_min);
static uint8_T SOC_Fcn_Calc_IntgRate(uint16_T rtu_U16_cell_v_min, uint16_T
  rtu_U16_CV_Est, int16_T rtu_TEMP);
static int32_T SOC_DisChgCapacity02CT25_LUT(void);
static int16_T SOC_IfActionSubsystem3(void);
static int16_T SOC_IfActionSubsystem1(void);
static uint16_T SOC_Fcn_TSOC_dispfollow(uint16_T rtu_U16_PackTSOCDisp, int16_T
  rtu_S16_pack_tsoc, int16_T rtu_S16_BSOCInc, int32_T rtu_S32_cell_current,
  uint8_T rtu_Vxx_IntgRate_1e1, DW_Fcn_TSOC_dispfollow_SOC_T *localDW);

/* Forward declaration for local functions */
static void SOC_enter_internal_Integration(const int32_T *Product, const int32_T
  *DataTypeConversion3);
static void SOC_enter_internal_CycleSave(uint8_T *Vsx_NVMStoreFlag);
static void SOC_enter_internal_EndOfCharge(uint8_T *Vxx_IntgRate_1e1_p, const
  uint16_T *Vxx_Cell_VCalc);
static void SOC_Fcn_CalcFullDischgCap(uint32_T U32_FCC_PackHisChgCap, uint32_T
  U32_FCC_PackHisDisChgCap, uint32_T U32_PackHisChgCap, uint32_T
  U32_PackHisDisChgCap, const int16_T *DataTypeConversion3_j, uint32_T *U32_FCC,
  uint8_T *U8_FCC_Update_Flag);
static void SOC_clearCorrectCnt(void);
static int16_T look1_iu16bs16lu32n16t_0VE5fSoq(uint16_T u0, const int16_T bp0[],
  const int16_T table[], uint32_T maxIndex)
{
  uint32_T frac;
  uint32_T iLeft;
  int16_T yL_0d0;
  uint16_T tmp;

  /* Column-major Lookup 1-D
     Canonical function name: look1_iu16bs16lu32n16ts16Ds32_binlcs
     Search method: 'binary'
     Use previous index: 'off'
     Interpolation method: 'Linear point-slope'
     Extrapolation method: 'Clip'
     Use last breakpoint for index at or above upper limit: 'off'
     Remove protection against out-of-range input in generated code: 'off'
     Rounding mode: 'simplest'
   */
  /* Prelookup - Index and Fraction
     Index Search method: 'binary'
     Extrapolation method: 'Clip'
     Use previous index: 'off'
     Use last breakpoint for index at or above upper limit: 'off'
     Remove protection against out-of-range input in generated code: 'off'
     Rounding mode: 'simplest'
   */
  tmp = u0;
  if (u0 > 32767) {
    tmp = 32767U;
  }

  if (u0 < bp0[0U]) {
    iLeft = 0U;
    frac = 0U;
  } else if ((int16_T)tmp < bp0[maxIndex]) {
    uint32_T iRght;

    /* Binary Search */
    frac = maxIndex >> 1U;
    iLeft = 0U;
    iRght = maxIndex;
    while (iRght - iLeft > 1U) {
      if ((int16_T)tmp < bp0[frac]) {
        iRght = frac;
      } else {
        iLeft = frac;
      }

      frac = (iRght + iLeft) >> 1U;
    }

    frac = ((u0 - (uint32_T)bp0[iLeft]) << 16) / (uint32_T)(bp0[iLeft + 1U] -
      bp0[iLeft]);
  } else {
    iLeft = maxIndex - 1U;
    frac = 65536U;
  }

  /* Column-major Interpolation 1-D
     Interpolation method: 'Linear point-slope'
     Use last breakpoint for index at or above upper limit: 'off'
     Rounding mode: 'simplest'
     Overflow mode: 'wrapping'
   */
  yL_0d0 = table[iLeft];
  return (int16_T)((int16_T)(((table[iLeft + 1U] - yL_0d0) * (int32_T)frac) >>
    16) + yL_0d0);
}

static uint32_T binsearch_u32s16(int16_T u, const int16_T bp[], uint32_T
  startIndex, uint32_T maxIndex)
{
  uint32_T bpIdx;
  uint32_T bpIndex;
  uint32_T iRght;

  /* Binary Search */
  bpIdx = startIndex;
  bpIndex = 0U;
  iRght = maxIndex;
  while (iRght - bpIndex > 1U) {
    if (u < bp[bpIdx]) {
      iRght = bpIdx;
    } else {
      bpIndex = bpIdx;
    }

    bpIdx = (iRght + bpIndex) >> 1U;
  }

  return bpIndex;
}

static int32_T look1_is16lu32n31ts32D_YGWwucq3(int16_T u0, const int16_T bp0[],
  const int32_T table[], uint32_T maxIndex)
{
  int32_T y;
  int32_T yL_0d0;
  int32_T yR_0d0;
  uint32_T frac;
  uint32_T iLeft;

  /* Column-major Lookup 1-D
     Canonical function name: look1_is16lu32n31ts32Du32_binlcse
     Search method: 'binary'
     Use previous index: 'off'
     Interpolation method: 'Linear point-slope'
     Extrapolation method: 'Clip'
     Use last breakpoint for index at or above upper limit: 'off'
     Remove protection against out-of-range input in generated code: 'off'
     Rounding mode: 'simplest'
   */
  /* Prelookup - Index and Fraction
     Index Search method: 'binary'
     Extrapolation method: 'Clip'
     Use previous index: 'off'
     Use last breakpoint for index at or above upper limit: 'off'
     Remove protection against out-of-range input in generated code: 'off'
     Rounding mode: 'simplest'
   */
  if (u0 <= bp0[0U]) {
    iLeft = 0U;
    frac = 0U;
  } else if (u0 < bp0[maxIndex]) {
    uint32_T iRght;

    /* Binary Search */
    frac = maxIndex >> 1U;
    iLeft = 0U;
    iRght = maxIndex;
    while (iRght - iLeft > 1U) {
      if (u0 < bp0[frac]) {
        iRght = frac;
      } else {
        iLeft = frac;
      }

      frac = (iRght + iLeft) >> 1U;
    }

    int16_T bpLeftVar;
    bpLeftVar = bp0[iLeft];
    frac = div_nzp_repeat_u32((uint32_T)(u0 - bpLeftVar) << 16, (uint32_T)
      (bp0[iLeft + 1U] - bpLeftVar), 15U);
  } else {
    iLeft = maxIndex - 1U;
    frac = 2147483648U;
  }

  /* Column-major Interpolation 1-D
     Interpolation method: 'Linear point-slope'
     Use last breakpoint for index at or above upper limit: 'off'
     Rounding mode: 'simplest'
     Overflow mode: 'wrapping'
   */
  yR_0d0 = table[iLeft + 1U];
  yL_0d0 = table[iLeft];
  if (yR_0d0 >= yL_0d0) {
    y = (int32_T)mul_u32_loSR(frac, (uint32_T)yR_0d0 - (uint32_T)yL_0d0, 31U) +
      yL_0d0;
  } else {
    y = yL_0d0 - (int32_T)mul_u32_loSR(frac, (uint32_T)yL_0d0 - (uint32_T)yR_0d0,
      31U);
  }

  return y;
}

static uint32_T plook_u32s16u32n16_binc_s(int16_T u, const int16_T bp[],
  uint32_T maxIndex, uint32_T *fraction)
{
  uint32_T bpIndex;

  /* Prelookup - Index and Fraction
     Index Search method: 'binary'
     Extrapolation method: 'Clip'
     Use previous index: 'off'
     Use last breakpoint for index at or above upper limit: 'off'
     Remove protection against out-of-range input in generated code: 'off'
     Rounding mode: 'simplest'
   */
  if (u <= bp[0U]) {
    bpIndex = 0U;
    *fraction = 0U;
  } else if (u < bp[maxIndex]) {
    int16_T bpLeftVar;
    bpIndex = binsearch_u32s16(u, bp, maxIndex >> 1U, maxIndex);
    bpLeftVar = bp[bpIndex];
    *fraction = ((uint32_T)(u - bpLeftVar) << 16) / (uint32_T)(bp[bpIndex + 1U]
      - bpLeftVar);
  } else {
    bpIndex = maxIndex - 1U;
    *fraction = 65536U;
  }

  return bpIndex;
}

static uint32_T plook_u32s32u32n16_binc_s(int32_T u, const int32_T bp[],
  uint32_T maxIndex, uint32_T *fraction)
{
  uint32_T bpIndex;

  /* Prelookup - Index and Fraction
     Index Search method: 'binary'
     Extrapolation method: 'Clip'
     Use previous index: 'off'
     Use last breakpoint for index at or above upper limit: 'off'
     Remove protection against out-of-range input in generated code: 'off'
     Rounding mode: 'simplest'
   */
  if (u <= bp[0U]) {
    bpIndex = 0U;
    *fraction = 0U;
  } else if (u < bp[maxIndex]) {
    int32_T bpLeftVar;
    bpIndex = binsearch_u32s32(u, bp, maxIndex >> 1U, maxIndex);
    bpLeftVar = bp[bpIndex];
    *fraction = div_nzp_repeat_u32((uint32_T)u - (uint32_T)bpLeftVar, (uint32_T)
      bp[bpIndex + 1U] - (uint32_T)bpLeftVar, 16U);
  } else {
    bpIndex = maxIndex - 1U;
    *fraction = 65536U;
  }

  return bpIndex;
}

static uint16_T intrp3d_u16u32u32n16l_se(const uint32_T bpIndex[], const
  uint32_T frac[], const uint16_T table[], const uint32_T stride[])
{
  uint32_T offset_0d;
  uint32_T offset_2d;
  uint16_T y;
  uint16_T yL_0d0;
  uint16_T yL_1d;
  uint16_T yL_2d;
  uint16_T yR_0d0;

  /* Column-major Interpolation 3-D
     Interpolation method: 'Linear point-slope'
     Use last breakpoint for index at or above upper limit: 'off'
     Rounding mode: 'simplest'
     Overflow mode: 'wrapping'
   */
  offset_2d = (bpIndex[2U] * stride[2U] + bpIndex[1U] * stride[1U]) + bpIndex[0U];
  yR_0d0 = table[offset_2d + 1U];
  yL_0d0 = table[offset_2d];
  if (yR_0d0 >= yL_0d0) {
    yL_1d = (uint16_T)((uint32_T)(uint16_T)(((uint16_T)((uint32_T)yR_0d0 -
      yL_0d0) * frac[0U]) >> 16) + yL_0d0);
  } else {
    yL_1d = (uint16_T)((uint32_T)yL_0d0 - (uint16_T)(((uint16_T)((uint32_T)
      yL_0d0 - yR_0d0) * frac[0U]) >> 16));
  }

  offset_0d = offset_2d + stride[1U];
  yR_0d0 = table[offset_0d + 1U];
  yL_0d0 = table[offset_0d];
  if (yR_0d0 >= yL_0d0) {
    yR_0d0 = (uint16_T)((uint32_T)(uint16_T)(((uint16_T)((uint32_T)yR_0d0 -
      yL_0d0) * frac[0U]) >> 16) + yL_0d0);
  } else {
    yR_0d0 = (uint16_T)((uint32_T)yL_0d0 - (uint16_T)(((uint16_T)((uint32_T)
      yL_0d0 - yR_0d0) * frac[0U]) >> 16));
  }

  if (yR_0d0 >= yL_1d) {
    yL_2d = (uint16_T)((uint32_T)(uint16_T)(((uint16_T)((uint32_T)yR_0d0 - yL_1d)
      * frac[1U]) >> 16) + yL_1d);
  } else {
    yL_2d = (uint16_T)((uint32_T)yL_1d - (uint16_T)(((uint16_T)((uint32_T)yL_1d
      - yR_0d0) * frac[1U]) >> 16));
  }

  offset_2d += stride[2U];
  yR_0d0 = table[offset_2d + 1U];
  yL_0d0 = table[offset_2d];
  if (yR_0d0 >= yL_0d0) {
    yL_1d = (uint16_T)((uint32_T)(uint16_T)(((uint16_T)((uint32_T)yR_0d0 -
      yL_0d0) * frac[0U]) >> 16) + yL_0d0);
  } else {
    yL_1d = (uint16_T)((uint32_T)yL_0d0 - (uint16_T)(((uint16_T)((uint32_T)
      yL_0d0 - yR_0d0) * frac[0U]) >> 16));
  }

  offset_0d = offset_2d + stride[1U];
  yR_0d0 = table[offset_0d + 1U];
  yL_0d0 = table[offset_0d];
  if (yR_0d0 >= yL_0d0) {
    yR_0d0 = (uint16_T)((uint32_T)(uint16_T)(((uint16_T)((uint32_T)yR_0d0 -
      yL_0d0) * frac[0U]) >> 16) + yL_0d0);
  } else {
    yR_0d0 = (uint16_T)((uint32_T)yL_0d0 - (uint16_T)(((uint16_T)((uint32_T)
      yL_0d0 - yR_0d0) * frac[0U]) >> 16));
  }

  if (yR_0d0 >= yL_1d) {
    yR_0d0 = (uint16_T)((uint32_T)(uint16_T)(((uint16_T)((uint32_T)yR_0d0 -
      yL_1d) * frac[1U]) >> 16) + yL_1d);
  } else {
    yR_0d0 = (uint16_T)((uint32_T)yL_1d - (uint16_T)(((uint16_T)((uint32_T)yL_1d
      - yR_0d0) * frac[1U]) >> 16));
  }

  if (yR_0d0 >= yL_2d) {
    y = (uint16_T)((uint32_T)(uint16_T)(((uint16_T)((uint32_T)yR_0d0 - yL_2d) *
      frac[2U]) >> 16) + yL_2d);
  } else {
    y = (uint16_T)((uint32_T)yL_2d - (uint16_T)(((uint16_T)((uint32_T)yL_2d -
      yR_0d0) * frac[2U]) >> 16));
  }

  return y;
}

static uint32_T binsearch_u32s32(int32_T u, const int32_T bp[], uint32_T
  startIndex, uint32_T maxIndex)
{
  uint32_T bpIdx;
  uint32_T bpIndex;
  uint32_T iRght;

  /* Binary Search */
  bpIdx = startIndex;
  bpIndex = 0U;
  iRght = maxIndex;
  while (iRght - bpIndex > 1U) {
    if (u < bp[bpIdx]) {
      iRght = bpIdx;
    } else {
      bpIndex = bpIdx;
    }

    bpIdx = (iRght + bpIndex) >> 1U;
  }

  return bpIndex;
}

static uint8_T look2_is32lu16n8tu8_binlcse(int32_T u0, int32_T u1, const int32_T
  bp0[], const int32_T bp1[], const uint8_T table[], const uint32_T maxIndex[],
  uint32_T stride)
{
  int32_T bpLeftVar;
  uint32_T bpIndices[2];
  uint32_T bpIdx;
  uint32_T iLeft;
  uint32_T iRght;
  uint16_T fractions[2];
  uint16_T frac;
  uint8_T y;
  uint8_T yL_0d0;
  uint8_T yL_1d;
  uint8_T yR_0d0;

  /* Column-major Lookup 2-D
     Search method: 'binary'
     Use previous index: 'off'
     Interpolation method: 'Linear point-slope'
     Extrapolation method: 'Clip'
     Use last breakpoint for index at or above upper limit: 'off'
     Remove protection against out-of-range input in generated code: 'off'
     Rounding mode: 'simplest'
   */
  /* Prelookup - Index and Fraction
     Index Search method: 'binary'
     Extrapolation method: 'Clip'
     Use previous index: 'off'
     Use last breakpoint for index at or above upper limit: 'off'
     Remove protection against out-of-range input in generated code: 'off'
     Rounding mode: 'simplest'
   */
  if (u0 <= bp0[0U]) {
    iLeft = 0U;
    frac = 0U;
  } else if (u0 < bp0[maxIndex[0U]]) {
    /* Binary Search */
    bpIdx = maxIndex[0U] >> 1U;
    iLeft = 0U;
    iRght = maxIndex[0U];
    while (iRght - iLeft > 1U) {
      if (u0 < bp0[bpIdx]) {
        iRght = bpIdx;
      } else {
        iLeft = bpIdx;
      }

      bpIdx = (iRght + iLeft) >> 1U;
    }

    bpLeftVar = bp0[iLeft];
    frac = (uint16_T)div_nzp_repeat_u32((uint32_T)u0 - (uint32_T)bpLeftVar,
      (uint32_T)bp0[iLeft + 1U] - (uint32_T)bpLeftVar, 8U);
  } else {
    iLeft = maxIndex[0U] - 1U;
    frac = 256U;
  }

  fractions[0U] = frac;
  bpIndices[0U] = iLeft;

  /* Prelookup - Index and Fraction
     Index Search method: 'binary'
     Extrapolation method: 'Clip'
     Use previous index: 'off'
     Use last breakpoint for index at or above upper limit: 'off'
     Remove protection against out-of-range input in generated code: 'off'
     Rounding mode: 'simplest'
   */
  if (u1 <= bp1[0U]) {
    iLeft = 0U;
    frac = 0U;
  } else if (u1 < bp1[maxIndex[1U]]) {
    /* Binary Search */
    bpIdx = maxIndex[1U] >> 1U;
    iLeft = 0U;
    iRght = maxIndex[1U];
    while (iRght - iLeft > 1U) {
      if (u1 < bp1[bpIdx]) {
        iRght = bpIdx;
      } else {
        iLeft = bpIdx;
      }

      bpIdx = (iRght + iLeft) >> 1U;
    }

    bpLeftVar = bp1[iLeft];
    frac = (uint16_T)div_nzp_repeat_u32((uint32_T)u1 - (uint32_T)bpLeftVar,
      (uint32_T)bp1[iLeft + 1U] - (uint32_T)bpLeftVar, 8U);
  } else {
    iLeft = maxIndex[1U] - 1U;
    frac = 256U;
  }

  /* Column-major Interpolation 2-D
     Interpolation method: 'Linear point-slope'
     Use last breakpoint for index at or above upper limit: 'off'
     Rounding mode: 'simplest'
     Overflow mode: 'wrapping'
   */
  bpIdx = iLeft * stride + bpIndices[0U];
  yR_0d0 = table[bpIdx + 1U];
  yL_0d0 = table[bpIdx];
  if (yR_0d0 >= yL_0d0) {
    yL_1d = (uint8_T)((uint32_T)(uint8_T)(((uint32_T)(uint8_T)((uint32_T)yR_0d0
      - yL_0d0) * fractions[0U]) >> 8) + yL_0d0);
  } else {
    yL_1d = (uint8_T)((uint32_T)yL_0d0 - (uint8_T)(((uint32_T)(uint8_T)
      ((uint32_T)yL_0d0 - yR_0d0) * fractions[0U]) >> 8));
  }

  bpIdx += stride;
  yR_0d0 = table[bpIdx + 1U];
  yL_0d0 = table[bpIdx];
  if (yR_0d0 >= yL_0d0) {
    yR_0d0 = (uint8_T)((uint32_T)(uint8_T)(((uint32_T)(uint8_T)((uint32_T)yR_0d0
      - yL_0d0) * fractions[0U]) >> 8) + yL_0d0);
  } else {
    yR_0d0 = (uint8_T)((uint32_T)yL_0d0 - (uint8_T)(((uint32_T)(uint8_T)
      ((uint32_T)yL_0d0 - yR_0d0) * fractions[0U]) >> 8));
  }

  if (yR_0d0 >= yL_1d) {
    y = (uint8_T)((uint32_T)(uint8_T)(((uint32_T)(uint8_T)((uint32_T)yR_0d0 -
      yL_1d) * frac) >> 8) + yL_1d);
  } else {
    y = (uint8_T)((uint32_T)yL_1d - (uint8_T)(((uint32_T)(uint8_T)((uint32_T)
      yL_1d - yR_0d0) * frac) >> 8));
  }

  return y;
}

static uint16_T look2_is16s32lu32n16tu_stXCSt1i(int16_T u0, int32_T u1, const
  int16_T bp0[], const int32_T bp1[], const uint16_T table[], const uint32_T
  maxIndex[], uint32_T stride)
{
  uint32_T bpIndices[2];
  uint32_T fractions[2];
  uint32_T bpIdx;
  uint32_T frac;
  uint32_T iLeft;
  uint16_T y;
  uint16_T yL_0d0;
  uint16_T yL_1d;
  uint16_T yR_0d0;

  /* Column-major Lookup 2-D
     Canonical function name: look2_is16s32lu32n16tu16_binlcse
     Search method: 'binary'
     Use previous index: 'off'
     Interpolation method: 'Linear point-slope'
     Extrapolation method: 'Clip'
     Use last breakpoint for index at or above upper limit: 'off'
     Remove protection against out-of-range input in generated code: 'off'
     Rounding mode: 'simplest'
   */
  /* Prelookup - Index and Fraction
     Index Search method: 'binary'
     Extrapolation method: 'Clip'
     Use previous index: 'off'
     Use last breakpoint for index at or above upper limit: 'off'
     Remove protection against out-of-range input in generated code: 'off'
     Rounding mode: 'simplest'
   */
  if (u0 <= bp0[0U]) {
    iLeft = 0U;
    frac = 0U;
  } else if (u0 < bp0[maxIndex[0U]]) {
    /* Binary Search */
    bpIdx = maxIndex[0U] >> 1U;
    iLeft = 0U;
    frac = maxIndex[0U];
    while (frac - iLeft > 1U) {
      if (u0 < bp0[bpIdx]) {
        frac = bpIdx;
      } else {
        iLeft = bpIdx;
      }

      bpIdx = (frac + iLeft) >> 1U;
    }

    int16_T bpLeftVar;
    bpLeftVar = bp0[iLeft];
    frac = ((uint32_T)(u0 - bpLeftVar) << 16) / (uint32_T)(bp0[iLeft + 1U] -
      bpLeftVar);
  } else {
    iLeft = maxIndex[0U] - 1U;
    frac = 65536U;
  }

  fractions[0U] = frac;
  bpIndices[0U] = iLeft;

  /* Prelookup - Index and Fraction
     Index Search method: 'binary'
     Extrapolation method: 'Clip'
     Use previous index: 'off'
     Use last breakpoint for index at or above upper limit: 'off'
     Remove protection against out-of-range input in generated code: 'off'
     Rounding mode: 'simplest'
   */
  if (u1 <= bp1[0U]) {
    iLeft = 0U;
    frac = 0U;
  } else if (u1 < bp1[maxIndex[1U]]) {
    /* Binary Search */
    bpIdx = maxIndex[1U] >> 1U;
    iLeft = 0U;
    frac = maxIndex[1U];
    while (frac - iLeft > 1U) {
      if (u1 < bp1[bpIdx]) {
        frac = bpIdx;
      } else {
        iLeft = bpIdx;
      }

      bpIdx = (frac + iLeft) >> 1U;
    }

    int32_T bpLeftVar_0;
    bpLeftVar_0 = bp1[iLeft];
    frac = div_nzp_repeat_u32((uint32_T)u1 - (uint32_T)bpLeftVar_0, (uint32_T)
      bp1[iLeft + 1U] - (uint32_T)bpLeftVar_0, 16U);
  } else {
    iLeft = maxIndex[1U] - 1U;
    frac = 65536U;
  }

  /* Column-major Interpolation 2-D
     Interpolation method: 'Linear point-slope'
     Use last breakpoint for index at or above upper limit: 'off'
     Rounding mode: 'simplest'
     Overflow mode: 'wrapping'
   */
  bpIdx = iLeft * stride + bpIndices[0U];
  yR_0d0 = table[bpIdx + 1U];
  yL_0d0 = table[bpIdx];
  if (yR_0d0 >= yL_0d0) {
    yL_1d = (uint16_T)((uint32_T)(uint16_T)(((uint16_T)((uint32_T)yR_0d0 -
      yL_0d0) * fractions[0U]) >> 16) + yL_0d0);
  } else {
    yL_1d = (uint16_T)((uint32_T)yL_0d0 - (uint16_T)(((uint16_T)((uint32_T)
      yL_0d0 - yR_0d0) * fractions[0U]) >> 16));
  }

  bpIdx += stride;
  yR_0d0 = table[bpIdx + 1U];
  yL_0d0 = table[bpIdx];
  if (yR_0d0 >= yL_0d0) {
    yR_0d0 = (uint16_T)((uint32_T)(uint16_T)(((uint16_T)((uint32_T)yR_0d0 -
      yL_0d0) * fractions[0U]) >> 16) + yL_0d0);
  } else {
    yR_0d0 = (uint16_T)((uint32_T)yL_0d0 - (uint16_T)(((uint16_T)((uint32_T)
      yL_0d0 - yR_0d0) * fractions[0U]) >> 16));
  }

  if (yR_0d0 >= yL_1d) {
    y = (uint16_T)((uint32_T)(uint16_T)(((uint16_T)((uint32_T)yR_0d0 - yL_1d) *
      frac) >> 16) + yL_1d);
  } else {
    y = (uint16_T)((uint32_T)yL_1d - (uint16_T)(((uint16_T)((uint32_T)yL_1d -
      yR_0d0) * frac) >> 16));
  }

  return y;
}

static uint8_T look2_is32s16lu32tu8_binfcae(int32_T u0, int16_T u1, const
  int32_T bp0[], const int16_T bp1[], const uint8_T table[], const uint32_T
  maxIndex[], uint32_T stride)
{
  uint32_T bpIndices[2];
  uint32_T bpIdx;
  uint32_T iLeft;
  uint32_T iRght;

  /* Column-major Lookup 2-D
     Search method: 'binary'
     Use previous index: 'off'
     Interpolation method: 'Flat'
     Extrapolation method: 'Clip'
     Use last breakpoint for index at or above upper limit: 'on'
     Remove protection against out-of-range input in generated code: 'off'
   */
  /* Prelookup - Index only
     Index Search method: 'binary'
     Extrapolation method: 'Clip'
     Use previous index: 'off'
     Use last breakpoint for index at or above upper limit: 'on'
     Remove protection against out-of-range input in generated code: 'off'
   */
  if (u0 <= bp0[0U]) {
    iLeft = 0U;
  } else if (u0 < bp0[maxIndex[0U]]) {
    /* Binary Search */
    bpIdx = maxIndex[0U] >> 1U;
    iLeft = 0U;
    iRght = maxIndex[0U];
    while (iRght - iLeft > 1U) {
      if (u0 < bp0[bpIdx]) {
        iRght = bpIdx;
      } else {
        iLeft = bpIdx;
      }

      bpIdx = (iRght + iLeft) >> 1U;
    }
  } else {
    iLeft = maxIndex[0U];
  }

  bpIndices[0U] = iLeft;

  /* Prelookup - Index only
     Index Search method: 'binary'
     Extrapolation method: 'Clip'
     Use previous index: 'off'
     Use last breakpoint for index at or above upper limit: 'on'
     Remove protection against out-of-range input in generated code: 'off'
   */
  if (u1 <= bp1[0U]) {
    iLeft = 0U;
  } else if (u1 < bp1[maxIndex[1U]]) {
    /* Binary Search */
    bpIdx = maxIndex[1U] >> 1U;
    iLeft = 0U;
    iRght = maxIndex[1U];
    while (iRght - iLeft > 1U) {
      if (u1 < bp1[bpIdx]) {
        iRght = bpIdx;
      } else {
        iLeft = bpIdx;
      }

      bpIdx = (iRght + iLeft) >> 1U;
    }
  } else {
    iLeft = maxIndex[1U];
  }

  return table[iLeft * stride + bpIndices[0]];
}

static uint16_T look1_iu32lu32n16tu16_binlcse(uint32_T u0, const uint32_T bp0[],
  const uint16_T table[], uint32_T maxIndex)
{
  uint32_T frac;
  uint32_T iLeft;
  uint16_T y;
  uint16_T yL_0d0;
  uint16_T yR_0d0;

  /* Column-major Lookup 1-D
     Search method: 'binary'
     Use previous index: 'off'
     Interpolation method: 'Linear point-slope'
     Extrapolation method: 'Clip'
     Use last breakpoint for index at or above upper limit: 'off'
     Remove protection against out-of-range input in generated code: 'off'
     Rounding mode: 'simplest'
   */
  /* Prelookup - Index and Fraction
     Index Search method: 'binary'
     Extrapolation method: 'Clip'
     Use previous index: 'off'
     Use last breakpoint for index at or above upper limit: 'off'
     Remove protection against out-of-range input in generated code: 'off'
     Rounding mode: 'simplest'
   */
  if (u0 <= bp0[0U]) {
    iLeft = 0U;
    frac = 0U;
  } else if (u0 < bp0[maxIndex]) {
    uint32_T iRght;

    /* Binary Search */
    frac = maxIndex >> 1U;
    iLeft = 0U;
    iRght = maxIndex;
    while (iRght - iLeft > 1U) {
      if (u0 < bp0[frac]) {
        iRght = frac;
      } else {
        iLeft = frac;
      }

      frac = (iRght + iLeft) >> 1U;
    }

    frac = bp0[iLeft];
    frac = div_nzp_repeat_u32(u0 - frac, bp0[iLeft + 1U] - frac, 16U);
  } else {
    iLeft = maxIndex - 1U;
    frac = 65536U;
  }

  /* Column-major Interpolation 1-D
     Interpolation method: 'Linear point-slope'
     Use last breakpoint for index at or above upper limit: 'off'
     Rounding mode: 'simplest'
     Overflow mode: 'wrapping'
   */
  yR_0d0 = table[iLeft + 1U];
  yL_0d0 = table[iLeft];
  if (yR_0d0 >= yL_0d0) {
    y = (uint16_T)((uint32_T)(uint16_T)(((uint16_T)((uint32_T)yR_0d0 - yL_0d0) *
      frac) >> 16) + yL_0d0);
  } else {
    y = (uint16_T)((uint32_T)yL_0d0 - (uint16_T)(((uint16_T)((uint32_T)yL_0d0 -
      yR_0d0) * frac) >> 16));
  }

  return y;
}

static uint16_T look1_is32lu32n16tu16_binlcse(int32_T u0, const int32_T bp0[],
  const uint16_T table[], uint32_T maxIndex)
{
  uint32_T frac;
  uint32_T iLeft;
  uint16_T y;
  uint16_T yL_0d0;
  uint16_T yR_0d0;

  /* Column-major Lookup 1-D
     Search method: 'binary'
     Use previous index: 'off'
     Interpolation method: 'Linear point-slope'
     Extrapolation method: 'Clip'
     Use last breakpoint for index at or above upper limit: 'off'
     Remove protection against out-of-range input in generated code: 'off'
     Rounding mode: 'simplest'
   */
  /* Prelookup - Index and Fraction
     Index Search method: 'binary'
     Extrapolation method: 'Clip'
     Use previous index: 'off'
     Use last breakpoint for index at or above upper limit: 'off'
     Remove protection against out-of-range input in generated code: 'off'
     Rounding mode: 'simplest'
   */
  if (u0 <= bp0[0U]) {
    iLeft = 0U;
    frac = 0U;
  } else if (u0 < bp0[maxIndex]) {
    uint32_T iRght;

    /* Binary Search */
    frac = maxIndex >> 1U;
    iLeft = 0U;
    iRght = maxIndex;
    while (iRght - iLeft > 1U) {
      if (u0 < bp0[frac]) {
        iRght = frac;
      } else {
        iLeft = frac;
      }

      frac = (iRght + iLeft) >> 1U;
    }

    int32_T bpLeftVar;
    bpLeftVar = bp0[iLeft];
    frac = div_nzp_repeat_u32((uint32_T)u0 - (uint32_T)bpLeftVar, (uint32_T)
      bp0[iLeft + 1U] - (uint32_T)bpLeftVar, 16U);
  } else {
    iLeft = maxIndex - 1U;
    frac = 65536U;
  }

  /* Column-major Interpolation 1-D
     Interpolation method: 'Linear point-slope'
     Use last breakpoint for index at or above upper limit: 'off'
     Rounding mode: 'simplest'
     Overflow mode: 'wrapping'
   */
  yR_0d0 = table[iLeft + 1U];
  yL_0d0 = table[iLeft];
  if (yR_0d0 >= yL_0d0) {
    y = (uint16_T)((uint32_T)(uint16_T)(((uint16_T)((uint32_T)yR_0d0 - yL_0d0) *
      frac) >> 16) + yL_0d0);
  } else {
    y = (uint16_T)((uint32_T)yL_0d0 - (uint16_T)(((uint16_T)((uint32_T)yL_0d0 -
      yR_0d0) * frac) >> 16));
  }

  return y;
}

static uint8_T look1_is16lu16n8tu8_binlcse(int16_T u0, const int16_T bp0[],
  const uint8_T table[], uint32_T maxIndex)
{
  uint32_T iLeft;
  uint16_T frac;
  uint8_T y;
  uint8_T yL_0d0;
  uint8_T yR_0d0;

  /* Column-major Lookup 1-D
     Search method: 'binary'
     Use previous index: 'off'
     Interpolation method: 'Linear point-slope'
     Extrapolation method: 'Clip'
     Use last breakpoint for index at or above upper limit: 'off'
     Remove protection against out-of-range input in generated code: 'off'
     Rounding mode: 'simplest'
   */
  /* Prelookup - Index and Fraction
     Index Search method: 'binary'
     Extrapolation method: 'Clip'
     Use previous index: 'off'
     Use last breakpoint for index at or above upper limit: 'off'
     Remove protection against out-of-range input in generated code: 'off'
     Rounding mode: 'simplest'
   */
  if (u0 <= bp0[0U]) {
    iLeft = 0U;
    frac = 0U;
  } else if (u0 < bp0[maxIndex]) {
    uint32_T bpIdx;
    uint32_T iRght;

    /* Binary Search */
    bpIdx = maxIndex >> 1U;
    iLeft = 0U;
    iRght = maxIndex;
    while (iRght - iLeft > 1U) {
      if (u0 < bp0[bpIdx]) {
        iRght = bpIdx;
      } else {
        iLeft = bpIdx;
      }

      bpIdx = (iRght + iLeft) >> 1U;
    }

    int16_T bpLeftVar;
    bpLeftVar = bp0[iLeft];
    frac = (uint16_T)(((uint32_T)(u0 - bpLeftVar) << 8) / (uint32_T)(bp0[iLeft +
      1U] - bpLeftVar));
  } else {
    iLeft = maxIndex - 1U;
    frac = 256U;
  }

  /* Column-major Interpolation 1-D
     Interpolation method: 'Linear point-slope'
     Use last breakpoint for index at or above upper limit: 'off'
     Rounding mode: 'simplest'
     Overflow mode: 'wrapping'
   */
  yR_0d0 = table[iLeft + 1U];
  yL_0d0 = table[iLeft];
  if (yR_0d0 >= yL_0d0) {
    y = (uint8_T)((uint32_T)(uint8_T)(((uint32_T)(uint8_T)((uint32_T)yR_0d0 -
      yL_0d0) * frac) >> 8) + yL_0d0);
  } else {
    y = (uint8_T)((uint32_T)yL_0d0 - (uint8_T)(((uint32_T)(uint8_T)((uint32_T)
      yL_0d0 - yR_0d0) * frac) >> 8));
  }

  return y;
}

static uint32_T look1_is16lu32n31ts32D_Nho5tgyx(int16_T u0, const int16_T bp0[],
  const int32_T table[], uint32_T maxIndex)
{
  int32_T yL_0d0;
  int32_T yR_0d0;
  uint32_T frac;
  uint32_T iLeft;

  /* Column-major Lookup 1-D
     Canonical function name: look1_is16lu32n31ts32Du32Iu32_binlcse
     Search method: 'binary'
     Use previous index: 'off'
     Interpolation method: 'Linear point-slope'
     Extrapolation method: 'Clip'
     Use last breakpoint for index at or above upper limit: 'off'
     Remove protection against out-of-range input in generated code: 'off'
     Rounding mode: 'simplest'
   */
  /* Prelookup - Index and Fraction
     Index Search method: 'binary'
     Extrapolation method: 'Clip'
     Use previous index: 'off'
     Use last breakpoint for index at or above upper limit: 'off'
     Remove protection against out-of-range input in generated code: 'off'
     Rounding mode: 'simplest'
   */
  if (u0 <= bp0[0U]) {
    iLeft = 0U;
    frac = 0U;
  } else if (u0 < bp0[maxIndex]) {
    uint32_T iRght;

    /* Binary Search */
    frac = maxIndex >> 1U;
    iLeft = 0U;
    iRght = maxIndex;
    while (iRght - iLeft > 1U) {
      if (u0 < bp0[frac]) {
        iRght = frac;
      } else {
        iLeft = frac;
      }

      frac = (iRght + iLeft) >> 1U;
    }

    int16_T bpLeftVar;
    bpLeftVar = bp0[iLeft];
    frac = div_nzp_repeat_u32((uint32_T)(u0 - bpLeftVar) << 16, (uint32_T)
      (bp0[iLeft + 1U] - bpLeftVar), 15U);
  } else {
    iLeft = maxIndex - 1U;
    frac = 2147483648U;
  }

  /* Column-major Interpolation 1-D
     Interpolation method: 'Linear point-slope'
     Use last breakpoint for index at or above upper limit: 'off'
     Rounding mode: 'simplest'
     Overflow mode: 'wrapping'
   */
  yR_0d0 = table[iLeft + 1U];
  yL_0d0 = table[iLeft];
  if (yR_0d0 >= yL_0d0) {
    yR_0d0 = (int32_T)mul_u32_loSR(frac, (uint32_T)yR_0d0 - (uint32_T)yL_0d0,
      31U) + yL_0d0;
  } else {
    yR_0d0 = yL_0d0 - (int32_T)mul_u32_loSR(frac, (uint32_T)yL_0d0 - (uint32_T)
      yR_0d0, 31U);
  }

  return (uint32_T)yR_0d0;
}

static int32_T div_s32_sat(int32_T numerator, int32_T denominator)
{
  int32_T quotient;
  if (denominator == 0) {
    quotient = numerator >= 0 ? MAX_int32_T : MIN_int32_T;

    /* Divide by zero handler */
  } else {
    uint32_T tempAbsQuotient;
    boolean_T quotientNeedsNegation;
    quotientNeedsNegation = ((numerator < 0) != (denominator < 0));
    tempAbsQuotient = (numerator < 0 ? ~(uint32_T)numerator + 1U : (uint32_T)
                       numerator) / (denominator < 0 ? ~(uint32_T)denominator +
      1U : (uint32_T)denominator);
    if ((!quotientNeedsNegation) && (tempAbsQuotient >= 2147483647U)) {
      quotient = MAX_int32_T;
    } else if (quotientNeedsNegation && (tempAbsQuotient > 2147483647U)) {
      quotient = MIN_int32_T;
    } else {
      quotient = quotientNeedsNegation ? -/*MW:OvOk*/ ((int32_T)tempAbsQuotient)
        : (int32_T)tempAbsQuotient;
    }
  }

  return quotient;
}

static int32_T div_nzp_s32_round(int32_T numerator, int32_T denominator)
{
  uint32_T absDenominator;
  uint32_T absNumerator;
  uint32_T tempAbsQuotient;
  absNumerator = numerator < 0 ? ~(uint32_T)/*MW:OvOk*/ numerator + 1U :
    (uint32_T)numerator;
  absDenominator = denominator < 0 ? ~(uint32_T)/*MW:OvOk*/ denominator + 1U :
    (uint32_T)denominator;
  tempAbsQuotient = absNumerator / absDenominator;
  absNumerator %= absDenominator;
  absNumerator <<= 1U;
  if (absNumerator >= absDenominator) {
    tempAbsQuotient++;
  }

  return (numerator < 0) != (denominator < 0) ? -/*MW:OvOk*/ ((int32_T)
    tempAbsQuotient) : (int32_T)tempAbsQuotient;
}

static int32_T div_s32_round(int32_T numerator, int32_T denominator)
{
  int32_T quotient;
  if (denominator == 0) {
    quotient = numerator >= 0 ? MAX_int32_T : MIN_int32_T;

    /* Divide by zero handler */
  } else {
    uint32_T absDenominator;
    uint32_T absNumerator;
    uint32_T tempAbsQuotient;
    absNumerator = numerator < 0 ? ~(uint32_T)/*MW:OvOk*/ numerator + 1U :
      (uint32_T)numerator;
    absDenominator = denominator < 0 ? ~(uint32_T)/*MW:OvOk*/ denominator + 1U :
      (uint32_T)denominator;
    tempAbsQuotient = absNumerator / absDenominator;
    absNumerator %= absDenominator;
    absNumerator <<= 1U;
    if (absNumerator >= absDenominator) {
      tempAbsQuotient++;
    }

    quotient = (numerator < 0) != (denominator < 0) ? -/*MW:OvOk*/ ((int32_T)
      tempAbsQuotient) : (int32_T)tempAbsQuotient;
  }

  return quotient;
}

static void mul_wide_s32(int32_T in0, int32_T in1, uint32_T *ptrOutBitsHi,
  uint32_T *ptrOutBitsLo)
{
  uint32_T absIn0;
  uint32_T absIn1;
  uint32_T in0Hi;
  uint32_T in0Lo;
  uint32_T in1Hi;
  uint32_T productHiLo;
  uint32_T productLoHi;
  absIn0 = in0 < 0 ? ~(uint32_T)/*MW:OvOk*/ in0 + 1U : (uint32_T)in0;
  absIn1 = in1 < 0 ? ~(uint32_T)/*MW:OvOk*/ in1 + 1U : (uint32_T)in1;
  in0Hi = absIn0 >> 16U;
  in0Lo = absIn0 & 65535U;
  in1Hi = absIn1 >> 16U;
  absIn0 = absIn1 & 65535U;
  productHiLo = in0Hi * absIn0;
  productLoHi = in0Lo * in1Hi;
  absIn0 *= in0Lo;
  absIn1 = 0U;
  in0Lo = (productLoHi << /*MW:OvBitwiseOk*/ 16U) + /*MW:OvCarryOk*/ absIn0;
  if (in0Lo < absIn0) {
    absIn1 = 1U;
  }

  absIn0 = in0Lo;
  in0Lo += /*MW:OvCarryOk*/ productHiLo << /*MW:OvBitwiseOk*/ 16U;
  if (in0Lo < absIn0) {
    absIn1++;
  }

  absIn0 = (((productLoHi >> 16U) + (productHiLo >> 16U)) + in0Hi * in1Hi) +
    absIn1;
  if ((in0 != 0) && ((in1 != 0) && ((in0 > 0) != (in1 > 0)))) {
    absIn0 = ~absIn0;
    in0Lo = ~in0Lo;
    in0Lo++;
    if (in0Lo == 0U) {
      absIn0++;
    }
  }

  *ptrOutBitsHi = absIn0;
  *ptrOutBitsLo = in0Lo;
}

static int32_T mul_s32_sat(int32_T a, int32_T b)
{
  int32_T result;
  uint32_T u32_chi;
  uint32_T u32_clo;
  mul_wide_s32(a, b, &u32_chi, &u32_clo);
  if (((int32_T)u32_chi > 0) || ((u32_chi == 0U) && (u32_clo >= 2147483648U))) {
    result = MAX_int32_T;
  } else if (((int32_T)u32_chi < -1) || (((int32_T)u32_chi == -1) && (u32_clo <
               2147483648U))) {
    result = MIN_int32_T;
  } else {
    result = (int32_T)u32_clo;
  }

  return result;
}

static uint32_T div_nzp_u32_round(uint32_T numerator, uint32_T denominator)
{
  uint32_T absNumerator;
  uint32_T quotient;
  quotient = numerator / denominator;
  absNumerator = numerator % denominator;
  if (absNumerator > 2147483647U) {
    quotient++;
  } else {
    absNumerator <<= 1U;
    if (absNumerator >= denominator) {
      quotient++;
    }
  }

  return quotient;
}

static void mul_wide_u32(uint32_T in0, uint32_T in1, uint32_T *ptrOutBitsHi,
  uint32_T *ptrOutBitsLo)
{
  uint32_T in0Hi;
  uint32_T in0Lo;
  uint32_T in1Hi;
  uint32_T in1Lo;
  uint32_T outBitsLo;
  uint32_T productHiLo;
  uint32_T productLoHi;
  in0Hi = in0 >> 16U;
  in0Lo = in0 & 65535U;
  in1Hi = in1 >> 16U;
  in1Lo = in1 & 65535U;
  productHiLo = in0Hi * in1Lo;
  productLoHi = in0Lo * in1Hi;
  in0Lo *= in1Lo;
  in1Lo = 0U;
  outBitsLo = (productLoHi << /*MW:OvBitwiseOk*/ 16U) + /*MW:OvCarryOk*/ in0Lo;
  if (outBitsLo < in0Lo) {
    in1Lo = 1U;
  }

  in0Lo = outBitsLo;
  outBitsLo += /*MW:OvCarryOk*/ productHiLo << /*MW:OvBitwiseOk*/ 16U;
  if (outBitsLo < in0Lo) {
    in1Lo++;
  }

  *ptrOutBitsHi = (((productLoHi >> 16U) + (productHiLo >> 16U)) + in0Hi * in1Hi)
    + in1Lo;
  *ptrOutBitsLo = outBitsLo;
}

static uint32_T mul_u32_sat(uint32_T a, uint32_T b)
{
  uint32_T result;
  uint32_T u32_chi;
  mul_wide_u32(a, b, &u32_chi, &result);
  if (u32_chi) {
    result = MAX_uint32_T;
  }

  return result;
}

static int32_T div_nde_s32_floor(int32_T numerator, int32_T denominator)
{
  return (((numerator < 0) != (denominator < 0)) && (numerator % denominator !=
           0) ? -1 : 0) + numerator / denominator;
}

static uint32_T div_u32_round(uint32_T numerator, uint32_T denominator)
{
  uint32_T quotient;
  if (denominator == 0U) {
    quotient = MAX_uint32_T;

    /* Divide by zero handler */
  } else {
    uint32_T absNumerator;
    quotient = numerator / denominator;
    absNumerator = numerator % denominator;
    if (absNumerator > 2147483647U) {
      quotient++;
    } else {
      absNumerator <<= 1U;
      if (absNumerator >= denominator) {
        quotient++;
      }
    }
  }

  return quotient;
}

static int32_T div_s32(int32_T numerator, int32_T denominator)
{
  int32_T quotient;
  if (denominator == 0) {
    quotient = numerator >= 0 ? MAX_int32_T : MIN_int32_T;

    /* Divide by zero handler */
  } else {
    uint32_T tempAbsQuotient;
    tempAbsQuotient = (numerator < 0 ? ~(uint32_T)numerator + 1U : (uint32_T)
                       numerator) / (denominator < 0 ? ~(uint32_T)denominator +
      1U : (uint32_T)denominator);
    quotient = (numerator < 0) != (denominator < 0) ? -/*MW:OvOk*/ ((int32_T)
      tempAbsQuotient) : (int32_T)tempAbsQuotient;
  }

  return quotient;
}

static uint32_T mul_u32_loSR(uint32_T a, uint32_T b, uint32_T aShift)
{
  uint32_T result;
  uint32_T u32_chi;
  mul_wide_u32(a, b, &u32_chi, &result);
  return u32_chi << /*MW:OvBitwiseOk*/ (32U - aShift) | result >> aShift;
}

static uint32_T div_nzp_repeat_u32(uint32_T numerator, uint32_T denominator,
  uint32_T nRepeatSub)
{
  uint32_T iRepeatSub;
  uint32_T localNumerator;
  uint32_T quotient;
  quotient = numerator / denominator;
  localNumerator = numerator % denominator;
  for (iRepeatSub = 0U; iRepeatSub < nRepeatSub; iRepeatSub++) {
    boolean_T numeratorExtraBit;
    numeratorExtraBit = (localNumerator >= 2147483648U);
    localNumerator <<= 1U;
    quotient <<= 1U;
    if (numeratorExtraBit || (localNumerator >= denominator)) {
      quotient++;
      localNumerator -= denominator;
    }
  }

  return quotient;
}

/*
 * System initialize for function-call system:
 *    '<S17>/Fcn_HLBSOCCalcPackBSOC'
 *    '<S95>/Fcn_HLBSOCCalcPackBSOC'
 */
static void SOC_Fcn_HLBSOCCalcPackBSOC_Init(int16_T *rty_S16_pack_bsoc)
{
  /* SystemInitialize for Chart: '<S22>/CellSOCFusion' */
  *rty_S16_pack_bsoc = 0;
}

/*
 * Output and update for function-call system:
 *    '<S17>/Fcn_HLBSOCCalcPackBSOC'
 *    '<S95>/Fcn_HLBSOCCalcPackBSOC'
 */
static void SOC_Fcn_HLBSOCCalcPackBSOC(int16_T rtu_S16_bsoc_max, int16_T
  rtu_S16_bsoc_min, int16_T *rty_S16_pack_bsoc)
{
  int32_T S32_maxsoc;
  int32_T S32_minsoc;

  /* Chart: '<S22>/CellSOCFusion' */
  if (rtu_S16_bsoc_max >= rtu_S16_bsoc_min) {
    S32_maxsoc = rtu_S16_bsoc_max;
    S32_minsoc = rtu_S16_bsoc_min;
  } else {
    S32_maxsoc = rtu_S16_bsoc_min;
    S32_minsoc = rtu_S16_bsoc_max;
  }

  if (S32_maxsoc - S32_minsoc >= constantPara.DEF_U16_DOD) {
    *rty_S16_pack_bsoc = 0;
  } else if (S32_maxsoc > constantPara.DEF_U16_DOD) {
    *rty_S16_pack_bsoc = (int16_T)S32_maxsoc;
  } else if (S32_minsoc < 0) {
    *rty_S16_pack_bsoc = (int16_T)S32_minsoc;
  } else {
    S32_maxsoc = div_s32_sat(constantPara.DEF_U16_DOD * S32_minsoc,
      (constantPara.DEF_U16_DOD - S32_maxsoc) + S32_minsoc);
    if (S32_maxsoc > 32767) {
      S32_maxsoc = 32767;
    } else if (S32_maxsoc < -32768) {
      S32_maxsoc = -32768;
    }

    *rty_S16_pack_bsoc = (int16_T)S32_maxsoc;
  }

  /* End of Chart: '<S22>/CellSOCFusion' */
}

/*
 * Output and update for function-call system:
 *    '<S17>/Fcn_OCVGetBSOC'
 *    '<S95>/Fcn_OCVGetBSOC'
 */
static int16_T SOC_Fcn_OCVGetBSOC(uint16_T rtu_U16_OCV_mV)
{
  /* Lookup_n-D: '<S23>/tab_OCV_BSOC' */
  return look1_iu16bs16lu32n16t_0VE5fSoq(rtu_U16_OCV_mV, Tab_OCV_BSOC.Focv_OCV,
    Tab_OCV_BSOC.Focv_BSOC, 21U);
}

/*
 * Output and update for atomic system:
 *    '<S24>/DisChgCapacity02C_LUT'
 *    '<S100>/DisChgCapacity02C_LUT'
 *    '<S119>/DisChgCapacity02C_LUT'
 */
static int32_T SOC_DisChgCapacity02C_LUT(int16_T rtu_S16_CellMinTemp_degc)
{
  /* Lookup_n-D: '<S27>/tab_Tem_Cap' */
  return look1_is16lu32n31ts32D_YGWwucq3(rtu_S16_CellMinTemp_degc,
    Tab_Tem_Cap.Fcap_Tem, Tab_Tem_Cap.Fcap_Cap, 6U);
}

/* Output and update for function-call system: '<S43>/Fcn_EDV_LUT' */
static uint16_T SOC_Fcn_EDV_LUT(int16_T rtu_S16_pack_tsoc, int32_T
  rtu_S32_cell_current, int16_T rtu_S16_temp_min)
{
  int32_T tmp;
  uint32_T bpIndices[3];
  uint32_T fractions[3];
  uint32_T frac;

  /* Lookup_n-D: '<S48>/tab_SOC_Cur_Tem_EDV' */
  bpIndices[0U] = plook_u32s16u32n16_binc_s(rtu_S16_pack_tsoc,
    Tab_SOC_Cur_Tem_EDV.Fedv_All_SOC, 26U, &frac);
  fractions[0U] = frac;

  /* Abs: '<S48>/Abs' */
  if (rtu_S32_cell_current < 0) {
    tmp = -rtu_S32_cell_current;
  } else {
    tmp = rtu_S32_cell_current;
  }

  /* Lookup_n-D: '<S48>/tab_SOC_Cur_Tem_EDV' incorporates:
   *  Abs: '<S48>/Abs'
   */
  bpIndices[1U] = plook_u32s32u32n16_binc_s(tmp,
    Tab_SOC_Cur_Tem_EDV.Fedv_All_Cur, 3U, &frac);
  fractions[1U] = frac;
  bpIndices[2U] = plook_u32s16u32n16_binc_s(rtu_S16_temp_min,
    Tab_SOC_Cur_Tem_EDV.Fedv_All_Tem, 5U, &frac);
  fractions[2U] = frac;
  return intrp3d_u16u32u32n16l_se(bpIndices, fractions,
    Tab_SOC_Cur_Tem_EDV.Fedv_All_EDV, SOC_ConstP.tab_SOC_Cur_Tem_EDV_dimSizes);
}

/* Output and update for function-call system: '<S43>/Fcn_Calc_IntgRate' */
static uint8_T SOC_Fcn_Calc_IntgRate(uint16_T rtu_U16_cell_v_min, uint16_T
  rtu_U16_CV_Est, int16_T rtu_TEMP)
{
  /* Lookup_n-D: '<S47>/tab_Tem_DeltaV_Rate' incorporates:
   *  DataTypeConversion: '<S47>/Data Type Conversion'
   *  DataTypeConversion: '<S47>/Data Type Conversion1'
   *  DataTypeConversion: '<S47>/Data Type Conversion2'
   *  Sum: '<S47>/Add'
   */
  return look2_is32lu16n8tu8_binlcse(rtu_U16_cell_v_min - rtu_U16_CV_Est,
    rtu_TEMP, Tab_Tem_DeltaV_Rate.Frat_2_Delta_EDV,
    Tab_Tem_DeltaV_Rate.Frat_2_Tem, Tab_Tem_DeltaV_Rate.Frat_2_Rate,
    SOC_ConstP.tab_Tem_DeltaV_Rate_maxIndex, 12U);
}

/*
 * Output and update for atomic system:
 *    '<S100>/DisChgCapacity02CT25_LUT'
 *    '<S119>/DisChgCapacity02CT25_LUT'
 */
static int32_T SOC_DisChgCapacity02CT25_LUT(void)
{
  uint32_T tmp;

  /* DataTypeConversion: '<S102>/Data Type Conversion1' incorporates:
   *  Constant: '<S102>/Constant'
   */
  tmp = constantPara.Fcap_25D_Cap;
  if (constantPara.Fcap_25D_Cap > 2147483647U) {
    tmp = 2147483647U;
  }

  return (int32_T)tmp;

  /* End of DataTypeConversion: '<S102>/Data Type Conversion1' */
}

/*
 * Output and update for action system:
 *    '<S133>/IfActionSubsystem3'
 *    '<S132>/IfActionSubsystem'
 */
static int16_T SOC_IfActionSubsystem3(void)
{
  /* SignalConversion generated from: '<S148>/Speed' incorporates:
   *  Constant: '<S148>/Constant'
   */
  return 1;
}

/*
 * Output and update for action system:
 *    '<S133>/IfActionSubsystem1'
 *    '<S132>/IfActionSubsystem1'
 */
static int16_T SOC_IfActionSubsystem1(void)
{
  /* SignalConversion generated from: '<S146>/Speed' incorporates:
   *  Constant: '<S146>/Constant1'
   */
  return 2;
}

/* Output and update for function-call system: '<S128>/Fcn_TSOC_dispfollow' */
static uint16_T SOC_Fcn_TSOC_dispfollow(uint16_T rtu_U16_PackTSOCDisp, int16_T
  rtu_S16_pack_tsoc, int16_T rtu_S16_BSOCInc, int32_T rtu_S32_cell_current,
  uint8_T rtu_Vxx_IntgRate_1e1, DW_Fcn_TSOC_dispfollow_SOC_T *localDW)
{
  uint16_T rty_U16_Pack_TSOCDisp_0;
  int32_T rtb_S32_USOC_disp;
  int16_T rtb_Divide_cf;
  int16_T rtb_Switch_d;
  uint16_T rtb_DataTypeConversion_ei;
  uint8_T rtb_Add_ac;

  /* If: '<S131>/If' incorporates:
   *  Abs: '<S152>/Abs'
   *  DataTypeConversion: '<S134>/Data Type Conversion'
   *  DataTypeConversion: '<S135>/Data Type Conversion1'
   */
  if ((rtu_S32_cell_current > 0) && (rtu_U16_PackTSOCDisp < rtu_S16_pack_tsoc))
  {
    /* Outputs for IfAction SubSystem: '<S131>/PositiveCurUSOC_dispCatchUSOC1' incorporates:
     *  ActionPort: '<S133>/Action Port'
     */
    /* DataTypeConversion: '<S150>/Data Type Conversion1' incorporates:
     *  DataTypeConversion: '<S150>/Data Type Conversion'
     *  Sum: '<S150>/Add'
     */
    rtb_S32_USOC_disp = rtu_S16_pack_tsoc - rtu_U16_PackTSOCDisp;

    /* If: '<S133>/If' */
    if (rtu_S32_cell_current < 20) {
      /* Outputs for IfAction SubSystem: '<S133>/IfActionSubsystem3' incorporates:
       *  ActionPort: '<S148>/Action Port'
       */
      rtb_Switch_d = SOC_IfActionSubsystem3();

      /* End of Outputs for SubSystem: '<S133>/IfActionSubsystem3' */
    } else if (rtb_S32_USOC_disp < 9) {
      /* Outputs for IfAction SubSystem: '<S133>/IfActionSubsystem' incorporates:
       *  ActionPort: '<S145>/Action Port'
       */
      rtb_Switch_d = SOC_IfActionSubsystem3();

      /* End of Outputs for SubSystem: '<S133>/IfActionSubsystem' */
    } else if (rtb_S32_USOC_disp < 50) {
      /* Outputs for IfAction SubSystem: '<S133>/IfActionSubsystem1' incorporates:
       *  ActionPort: '<S146>/Action Port'
       */
      rtb_Switch_d = SOC_IfActionSubsystem1();

      /* End of Outputs for SubSystem: '<S133>/IfActionSubsystem1' */
    } else {
      /* Outputs for IfAction SubSystem: '<S133>/IfActionSubsystem2' incorporates:
       *  ActionPort: '<S147>/Action Port'
       */
      /* SignalConversion generated from: '<S147>/Speed' incorporates:
       *  Constant: '<S147>/Constant1'
       */
      rtb_Switch_d = 5;

      /* End of Outputs for SubSystem: '<S133>/IfActionSubsystem2' */
    }

    /* End of If: '<S133>/If' */

    /* Chart: '<S133>/Sat_9940' incorporates:
     *  DataTypeConversion: '<S150>/Data Type Conversion'
     */
    rtb_S32_USOC_disp = rtu_S16_BSOCInc * rtb_Switch_d;
    if (rtb_S32_USOC_disp > 32767) {
      rtb_S32_USOC_disp = 32767;
    } else if (rtb_S32_USOC_disp < -32768) {
      rtb_S32_USOC_disp = -32768;
    }

    rtb_S32_USOC_disp += rtu_U16_PackTSOCDisp;
    if (rtb_S32_USOC_disp > 32767) {
      rtb_S32_USOC_disp = 32767;
    }

    rtb_Switch_d = (int16_T)rtb_S32_USOC_disp;
    if (rtb_S32_USOC_disp >= rtu_S16_pack_tsoc) {
      rtb_Switch_d = rtu_S16_pack_tsoc;
    }

    if ((rtu_U16_PackTSOCDisp <= 9940) && (rtb_Switch_d > 9940)) {
      rtb_Switch_d = 9940;
    } else if (rtu_U16_PackTSOCDisp > 9940) {
      rtb_Switch_d = (int16_T)rtu_U16_PackTSOCDisp;
    }

    /* End of Chart: '<S133>/Sat_9940' */
    /* End of Outputs for SubSystem: '<S131>/PositiveCurUSOC_dispCatchUSOC1' */
  } else if ((rtu_S32_cell_current < 0) && (rtu_U16_PackTSOCDisp >
              rtu_S16_pack_tsoc)) {
    /* Outputs for IfAction SubSystem: '<S131>/NegativeCurUSOC_dispCatchUSOC' incorporates:
     *  ActionPort: '<S132>/Action Port'
     */
    /* Sum: '<S143>/Add' incorporates:
     *  DataTypeConversion: '<S143>/Data Type Conversion'
     */
    rtb_Switch_d = (int16_T)((int16_T)rtu_U16_PackTSOCDisp - rtu_S16_pack_tsoc);

    /* Abs: '<S143>/Abs' */
    if (rtb_Switch_d < 0) {
      rtb_S32_USOC_disp = -rtb_Switch_d;
      if (-rtb_Switch_d > 32767) {
        rtb_S32_USOC_disp = 32767;
      }

      rtb_Switch_d = (int16_T)rtb_S32_USOC_disp;
    }

    /* End of Abs: '<S143>/Abs' */

    /* If: '<S132>/If' incorporates:
     *  DataTypeConversion: '<S143>/Data Type Conversion1'
     */
    if (rtu_S32_cell_current > -20) {
      /* Outputs for IfAction SubSystem: '<S132>/IfActionSubsystem3' incorporates:
       *  ActionPort: '<S141>/Action Port'
       */
      rtb_Switch_d = SOC_IfActionSubsystem3();

      /* End of Outputs for SubSystem: '<S132>/IfActionSubsystem3' */
    } else if (rtb_Switch_d < 9) {
      /* Outputs for IfAction SubSystem: '<S132>/IfActionSubsystem' incorporates:
       *  ActionPort: '<S138>/Action Port'
       */
      rtb_Switch_d = SOC_IfActionSubsystem3();

      /* End of Outputs for SubSystem: '<S132>/IfActionSubsystem' */
    } else if (rtb_Switch_d < 200) {
      /* Outputs for IfAction SubSystem: '<S132>/IfActionSubsystem1' incorporates:
       *  ActionPort: '<S139>/Action Port'
       */
      rtb_Switch_d = SOC_IfActionSubsystem1();

      /* End of Outputs for SubSystem: '<S132>/IfActionSubsystem1' */
    } else if (rtb_Switch_d < 400) {
      /* Outputs for IfAction SubSystem: '<S132>/IfActionSubsystem2' incorporates:
       *  ActionPort: '<S140>/Action Port'
       */
      /* SignalConversion generated from: '<S140>/Speed' incorporates:
       *  Constant: '<S140>/Constant1'
       */
      rtb_Switch_d = 3;

      /* End of Outputs for SubSystem: '<S132>/IfActionSubsystem2' */
    } else {
      /* Outputs for IfAction SubSystem: '<S132>/IfActionSubsystem4' incorporates:
       *  ActionPort: '<S142>/Action Port'
       */
      /* SignalConversion generated from: '<S142>/Speed' incorporates:
       *  Constant: '<S142>/Constant1'
       */
      rtb_Switch_d = 7;

      /* End of Outputs for SubSystem: '<S132>/IfActionSubsystem4' */
    }

    /* End of If: '<S132>/If' */

    /* Product: '<S137>/Divide' incorporates:
     *  Constant: '<S137>/Constant'
     */
    rtb_Divide_cf = (int16_T)(rtu_Vxx_IntgRate_1e1 / 10U);

    /* Switch: '<S137>/Switch' incorporates:
     *  RelationalOperator: '<S137>/Relational Operator'
     */
    if (rtb_Switch_d >= rtb_Divide_cf) {
      rtb_Divide_cf = rtb_Switch_d;
    }

    /* Sum: '<S137>/Add1' incorporates:
     *  DataTypeConversion: '<S143>/Data Type Conversion'
     *  Product: '<S137>/Product'
     *  Switch: '<S137>/Switch'
     */
    rtb_Switch_d = (int16_T)((int16_T)(rtu_S16_BSOCInc * rtb_Divide_cf) +
      (int16_T)rtu_U16_PackTSOCDisp);

    /* Switch: '<S137>/Switch2' incorporates:
     *  RelationalOperator: '<S137>/Relational Operator1'
     */
    if (rtb_Switch_d > rtu_S16_pack_tsoc) {
      /* DataTypeConversion: '<S137>/Data Type Conversion' */
      rtb_DataTypeConversion_ei = (uint16_T)rtb_Switch_d;
    } else {
      /* DataTypeConversion: '<S137>/Data Type Conversion' */
      rtb_DataTypeConversion_ei = (uint16_T)rtu_S16_pack_tsoc;
    }

    /* End of Switch: '<S137>/Switch2' */

    /* Chart: '<S137>/Sat_100' */
    if ((rtu_U16_PackTSOCDisp >= 100) && (rtb_DataTypeConversion_ei < 100)) {
      /* DataTypeConversion: '<S137>/Data Type Conversion1' */
      rtb_Switch_d = 100;
    } else {
      /* DataTypeConversion: '<S137>/Data Type Conversion1' */
      rtb_Switch_d = (int16_T)rtb_DataTypeConversion_ei;
    }

    /* End of Chart: '<S137>/Sat_100' */
    /* End of Outputs for SubSystem: '<S131>/NegativeCurUSOC_dispCatchUSOC' */
  } else {
    /* Outputs for IfAction SubSystem: '<S131>/USOC_dispWaitUSOC' incorporates:
     *  ActionPort: '<S136>/Action Port'
     */
    if (rtu_S16_BSOCInc < 0) {
      /* Abs: '<S152>/Abs' */
      rtb_Switch_d = (int16_T)-rtu_S16_BSOCInc;
    } else {
      /* Abs: '<S152>/Abs' */
      rtb_Switch_d = rtu_S16_BSOCInc;
    }

    /* Sum: '<S152>/Add' incorporates:
     *  Abs: '<S152>/Abs'
     *  Constant: '<S152>/Constant'
     *  RelationalOperator: '<S152>/Relational Operator'
     *  UnitDelay: '<S152>/Unit Delay'
     */
    rtb_Add_ac = (uint8_T)((uint32_T)(rtb_Switch_d > 0) +
      localDW->UnitDelay_DSTATE);

    /* Sum: '<S151>/Add1' incorporates:
     *  Constant: '<S154>/Constant'
     *  DataTypeConversion: '<S136>/Data Type Conversion'
     *  Math: '<S152>/Rem'
     *  Product: '<S151>/Product'
     *  RelationalOperator: '<S154>/Compare'
     */
    rtb_S32_USOC_disp = (rtb_Add_ac % 3 == 0) * rtu_S16_BSOCInc + (int16_T)
      rtu_U16_PackTSOCDisp;
    if (rtb_S32_USOC_disp > 32767) {
      rtb_S32_USOC_disp = 32767;
    } else if (rtb_S32_USOC_disp < -32768) {
      rtb_S32_USOC_disp = -32768;
    }

    rtb_Switch_d = (int16_T)rtb_S32_USOC_disp;

    /* Chart: '<S151>/Sat_100' incorporates:
     *  DataTypeConversion: '<S136>/Data Type Conversion'
     *  Sum: '<S151>/Add1'
     */
    if (((int16_T)rtu_U16_PackTSOCDisp >= 100) && (rtb_S32_USOC_disp < 100)) {
      /* SignalConversion generated from: '<S136>/USOC_disp' */
      rtb_Switch_d = 100;
    } else if (((int16_T)rtu_U16_PackTSOCDisp <= 9940) && (rtb_S32_USOC_disp >
                9940)) {
      /* SignalConversion generated from: '<S136>/USOC_disp' */
      rtb_Switch_d = 9940;
    } else if ((int16_T)rtu_U16_PackTSOCDisp > 9940) {
      /* SignalConversion generated from: '<S136>/USOC_disp' */
      rtb_Switch_d = (int16_T)rtu_U16_PackTSOCDisp;
    } else if (rtb_S32_USOC_disp <= 0) {
      /* SignalConversion generated from: '<S136>/USOC_disp' */
      rtb_Switch_d = 0;
    }

    /* End of Chart: '<S151>/Sat_100' */

    /* Update for UnitDelay: '<S152>/Unit Delay' */
    localDW->UnitDelay_DSTATE = rtb_Add_ac;

    /* End of Outputs for SubSystem: '<S131>/USOC_dispWaitUSOC' */
  }

  /* End of If: '<S131>/If' */

  /* Saturate: '<S131>/Saturation' */
  if (rtb_Switch_d > 10000) {
    rty_U16_Pack_TSOCDisp_0 = 10000U;
  } else if (rtb_Switch_d < 0) {
    rty_U16_Pack_TSOCDisp_0 = 0U;
  } else {
    rty_U16_Pack_TSOCDisp_0 = (uint16_T)rtb_Switch_d;
  }

  /* End of Saturate: '<S131>/Saturation' */
  return rty_U16_Pack_TSOCDisp_0;
}

/* Function for Chart: '<S15>/BSOCIntegrationCalc' */
static void SOC_enter_internal_Integration(const int32_T *Product, const int32_T
  *DataTypeConversion3)
{
  int32_T b;
  uint32_T qY;
  boolean_T tmp;
  tmp = ((Get_S32_gPackBSOC() < 0) && (*Product < MIN_int32_T
          - Get_S32_gPackBSOC()));
  if (tmp) {
    b = MIN_int32_T;
  } else if ((Get_S32_gPackBSOC() > 0) && (*Product > MAX_int32_T
              - Get_S32_gPackBSOC())) {
    b = MAX_int32_T;
  } else {
    b = Get_S32_gPackBSOC() + *Product;
  }

  if ((Get_S32_gPackBSOC() <= 99400) && (b > 99400)) {
    Set_S32_gPackBSOC(99400);
    SOC_B.Vxx_pack_bsoc_1e5 = 99400;
  } else {
    if (tmp) {
      b = MIN_int32_T;
    } else if ((Get_S32_gPackBSOC() > 0) && (*Product > MAX_int32_T
                - Get_S32_gPackBSOC())) {
      b = MAX_int32_T;
    } else {
      b = Get_S32_gPackBSOC() + *Product;
    }

    if (b < -50000) {
      Set_S32_gPackBSOC(-50000);
      SOC_B.Vxx_pack_bsoc_1e5 = -50000;

      /*  积分计算的SOC上限为99% */
    } else {
      if (tmp) {
        b = MIN_int32_T;
      } else if ((Get_S32_gPackBSOC() > 0) && (*Product > MAX_int32_T
                  - Get_S32_gPackBSOC())) {
        b = MAX_int32_T;
      } else {
        b = Get_S32_gPackBSOC() + *Product;
      }

      if (b >= 100000) {
        Set_S32_gPackBSOC(100000);
        SOC_B.Vxx_pack_bsoc_1e5 = 100000;
      } else {
        if (tmp) {
          Set_S32_gPackBSOC(MIN_int32_T);
        } else if ((Get_S32_gPackBSOC() > 0) && (*Product > MAX_int32_T
                    - Get_S32_gPackBSOC())) {
          Set_S32_gPackBSOC(MAX_int32_T);
        } else {
          Set_S32_gPackBSOC(Get_S32_gPackBSOC() + *Product);
        }

        SOC_B.Vxx_pack_bsoc_1e5 = Get_S32_gPackBSOC();
      }
    }
  }

  if (*DataTypeConversion3 < 0) {
    if (*DataTypeConversion3 <= MIN_int32_T) {
      b = MAX_int32_T;
    } else {
      b = -*DataTypeConversion3;
    }
  } else {
    b = *DataTypeConversion3;
  }

  if (b < constantPara.DEF_CELLSMALLCURRENT_LIMIT) {
    qY = SOC_DW.SmallCurrentCounter_u32 + /*MW:OvSatOk*/ 1U;
    if (SOC_DW.SmallCurrentCounter_u32 + 1U < SOC_DW.SmallCurrentCounter_u32) {
      qY = MAX_uint32_T;
    }

    SOC_DW.SmallCurrentCounter_u32 = qY;
  } else if ((b < constantPara.DEF_CELLSMALLCURRENT_LV2_LIMIT) &&
             (SOC_DW.SmallCurrentCounter_u32 >= 100U)) {
    qY = SOC_DW.SmallCurrentCounter_u32 -
      /*MW:operator MISRA2012:D4.1 CERT-C:INT30-C 'Justifying MISRA C rule violation'*/
      /*MW:OvSatOk*/ 100U;
    if (SOC_DW.SmallCurrentCounter_u32 - 100U > SOC_DW.SmallCurrentCounter_u32)
    {
      qY = 0U;
    }

    SOC_DW.SmallCurrentCounter_u32 = qY;
  } else {
    SOC_DW.SmallCurrentCounter_u32 = 0U;
  }
}

/* Function for Chart: '<S35>/DataStoreNVM' */
static void SOC_enter_internal_CycleSave(uint8_T *Vsx_NVMStoreFlag)
{
  int32_T tmp_1;
  int16_T tmp_0;
  uint16_T tmp;
  *Vsx_NVMStoreFlag = constantPara.DEF_NO_ACTIVE;
  if (get_Sxx_tsoc_disp() >= SOC_DW.TSOC_disp_Mark_u16) {
    tmp_1 = get_Sxx_tsoc_disp() - SOC_DW.TSOC_disp_Mark_u16;
    if (tmp_1 < 0) {
      tmp_1 = 0;
    }

    tmp = (uint16_T)tmp_1;
  } else {
    tmp_1 = SOC_DW.TSOC_disp_Mark_u16 - get_Sxx_tsoc_disp();
    if (tmp_1 < 0) {
      tmp_1 = 0;
    }

    tmp = (uint16_T)tmp_1;
  }

  if (get_Sxx_pack_bsoc() >= SOC_DW.PackBSOC_Mark_s16) {
    tmp_1 = get_Sxx_pack_bsoc() - SOC_DW.PackBSOC_Mark_s16;
    if (tmp_1 > 32767) {
      tmp_1 = 32767;
    } else if (tmp_1 < -32768) {
      tmp_1 = -32768;
    }

    tmp_0 = (int16_T)tmp_1;
  } else {
    tmp_1 = SOC_DW.PackBSOC_Mark_s16 - get_Sxx_pack_bsoc();
    if (tmp_1 > 32767) {
      tmp_1 = 32767;
    } else if (tmp_1 < -32768) {
      tmp_1 = -32768;
    }

    tmp_0 = (int16_T)tmp_1;
  }

  if ((tmp >= 500) || (tmp_0 > 500)) {
    *Vsx_NVMStoreFlag = constantPara.DEF_ACTIVE;
    SOC_DW.TSOC_disp_Mark_u16 = get_Sxx_tsoc_disp();
    SOC_DW.PackBSOC_Mark_s16 = get_Sxx_pack_bsoc();
  }
}

/* Function for Chart: '<S41>/EDVCorrection' */
static void SOC_enter_internal_EndOfCharge(uint8_T *Vxx_IntgRate_1e1_p, const
  uint16_T *Vxx_Cell_VCalc)
{
  int32_T Vxx_Cell_OCV;
  uint16_T cv_before;
  if (SOC_DW.cnt_50s == 500U) {
    SOC_DW.cnt_50s = 0U;
    cv_before = SOC_DW.cv_now;
    SOC_DW.cv_now = *Vxx_Cell_VCalc;
    if (((SOC_DW.cv_now <= cv_before) && (cv_before - SOC_DW.cv_now <= 1)) ||
        ((SOC_DW.cv_now > cv_before) && (SOC_DW.cv_now - cv_before <= 1))) {
      /*  防溢出 */
      if (SOC_DW.cvChgCnt < 12) {
        SOC_DW.cvChgCnt = (uint8_T)(SOC_DW.cvChgCnt + 2);
      }

      if ((SOC_DW.cvChgCnt >= 12) && (get_Vxx_cell_current() <= 200)) {
        SOC_DW.cvChgCnt = 0U;
        SOC_DW.OCVend = SOC_DW.cv_now - 14;

        /*  截止电流 0.28A */
      }
    } else if (SOC_DW.cvChgCnt != 0) {
      SOC_DW.cvChgCnt--;
    }
  } else {
    uint32_T qY;
    qY = SOC_DW.cnt_50s + /*MW:OvSatOk*/ 1U;
    if (SOC_DW.cnt_50s + 1U < SOC_DW.cnt_50s) {
      qY = MAX_uint32_T;
    }

    SOC_DW.cnt_50s = qY;
  }

  if (SOC_DW.cnt_state <= 3000) {
    SOC_DW.cnt_state++;
  }

  /*  固定充电末期电芯内阻为50毫欧 */
  Vxx_Cell_OCV = *Vxx_Cell_VCalc - mul_s32_sat(get_Vxx_cell_current(), 50) /
    1000;
  if (SOC_DW.OCVend < Vxx_Cell_OCV) {
    SOC_DW.OCVend = Vxx_Cell_OCV;
  }

  if (Vxx_Cell_OCV > 3900) {
    Vxx_Cell_OCV = div_s32_sat(mul_s32_sat(Vxx_Cell_OCV - 3900, 291),
      SOC_DW.OCVend - 3900);
    if (Vxx_Cell_OCV > 2147479747) {
      Vxx_Cell_OCV = MAX_int32_T;
    } else {
      Vxx_Cell_OCV += 3900;
    }
  }

  if ((get_Vxx_pack_tsoc() < 9850) && (((Vxx_Cell_OCV > 4185) &&
        (get_Vxx_cell_current() <= 100)) || ((Vxx_Cell_OCV > 4170) &&
        (get_Vxx_cell_current() <= 60)))) {
    *Vxx_IntgRate_1e1_p = 100U;
  } else if (Vxx_Cell_OCV > 3986) {
    uint8_T rtb_nDLookupTable;

    /* Outputs for Function Call SubSystem: '<S43>/EndOfCharge.Fcn_OCV2SOC' */
    /* Lookup_n-D: '<S45>/n-D Lookup Table' */
    cv_before = look1_is32lu32n16tu16_binlcse(Vxx_Cell_OCV,
      SOC_ConstP.nDLookupTable_bp01Data, SOC_ConstP.nDLookupTable_tableData, 10U);

    /* End of Outputs for SubSystem: '<S43>/EndOfCharge.Fcn_OCV2SOC' */
    if (cv_before > 32767) {
      cv_before = 32767U;
    }

    Vxx_Cell_OCV = cv_before - get_Vxx_pack_tsoc();
    if (Vxx_Cell_OCV > 32767) {
      Vxx_Cell_OCV = 32767;
    }

    /* Outputs for Function Call SubSystem: '<S43>/EndOfCharge.Fcn_delta2rate' */
    /* Lookup_n-D: '<S46>/n-D Lookup Table' */
    rtb_nDLookupTable = look1_is16lu16n8tu8_binlcse((int16_T)Vxx_Cell_OCV,
      SOC_ConstP.nDLookupTable_bp01Data_l, SOC_ConstP.nDLookupTable_tableData_n,
      2U);

    /* Switch: '<S46>/Switch' incorporates:
     *  Constant: '<S46>/Constant3'
     *  Constant: '<S46>/Constant4'
     *  RelationalOperator: '<S46>/Relational Operator'
     *  RelationalOperator: '<S46>/Relational Operator1'
     *  Switch: '<S46>/Switch1'
     */
    if (rtb_nDLookupTable <= 10) {
      /* Switch: '<S46>/Switch' */
      *Vxx_IntgRate_1e1_p = rtb_nDLookupTable;
    } else {
      uint8_T rtb_Switch1_f;
      if (SOC_DW.cnt_state >= 3000) {
        /* Saturate: '<S46>/Saturation1' incorporates:
         *  Switch: '<S46>/Switch1'
         */
        if (get_Vxx_cell_current() > 3000) {
          Vxx_Cell_OCV = 3000;
        } else if (get_Vxx_cell_current() < 500) {
          Vxx_Cell_OCV = 500;
        } else {
          Vxx_Cell_OCV = get_Vxx_cell_current();
        }

        /* Switch: '<S46>/Switch1' incorporates:
         *  Constant: '<S46>/Constant'
         *  Constant: '<S46>/Constant1'
         *  Constant: '<S46>/Constant2'
         *  DataTypeConversion: '<S46>/Data Type Conversion'
         *  Product: '<S46>/Divide'
         *  Saturate: '<S46>/Saturation1'
         *  Sum: '<S46>/Sum'
         *  Sum: '<S46>/Sum1'
         */
        rtb_Switch1_f = (uint8_T)(div_nde_s32_floor(Vxx_Cell_OCV - 500, 625) + 1);
      } else {
        /* Switch: '<S46>/Switch1' incorporates:
         *  Constant: '<S46>/Constant5'
         */
        rtb_Switch1_f = 5U;
      }

      /* Product: '<S46>/Divide1' incorporates:
       *  Sum: '<S46>/Sum2'
       */
      if (rtb_Switch1_f == 0) {
        rtb_nDLookupTable = MAX_uint8_T;

        /* Divide by zero handler */
      } else {
        rtb_nDLookupTable = (uint8_T)((uint32_T)(rtb_nDLookupTable - 10) /
          rtb_Switch1_f);
      }

      /* Switch: '<S46>/Switch' incorporates:
       *  Product: '<S46>/Divide1'
       *  Sum: '<S46>/Sum3'
       */
      *Vxx_IntgRate_1e1_p = (uint8_T)(rtb_nDLookupTable + 10);
    }

    /* End of Switch: '<S46>/Switch' */
    /* End of Outputs for SubSystem: '<S43>/EndOfCharge.Fcn_delta2rate' */
  } else {
    *Vxx_IntgRate_1e1_p = 10U;
  }
}

/* Function for Chart: '<S49>/FCCCalc' */
static void SOC_Fcn_CalcFullDischgCap(uint32_T U32_FCC_PackHisChgCap, uint32_T
  U32_FCC_PackHisDisChgCap, uint32_T U32_PackHisChgCap, uint32_T
  U32_PackHisDisChgCap, const int16_T *DataTypeConversion3_j, uint32_T *U32_FCC,
  uint8_T *U8_FCC_Update_Flag)
{
  uint32_T DeltaDisChgCap_u32;
  uint32_T qY;
  uint32_T rtb_Product2;
  if ((U32_PackHisChgCap >= U32_FCC_PackHisChgCap) && (U32_PackHisDisChgCap >
       U32_FCC_PackHisDisChgCap)) {
    DeltaDisChgCap_u32 = U32_PackHisDisChgCap -
      /*MW:operator MISRA2012:D4.1 CERT-C:INT30-C 'Justifying MISRA C rule violation'*/
      /*MW:OvSatOk*/ U32_FCC_PackHisDisChgCap;
    if (DeltaDisChgCap_u32 > U32_PackHisDisChgCap) {
      DeltaDisChgCap_u32 = 0U;
    }

    qY = U32_PackHisChgCap -
      /*MW:operator MISRA2012:D4.1 CERT-C:INT30-C 'Justifying MISRA C rule violation'*/
      /*MW:OvSatOk*/ U32_FCC_PackHisChgCap;
    if (qY > U32_PackHisChgCap) {
      qY = 0U;
    }

    /* Constant: '<S49>/Constant' */
    if ((DeltaDisChgCap_u32 > qY) && (*DataTypeConversion3_j >
         constantPara.Fmdl_FCC_Temp_Thr)) {
      /* Outputs for Function Call SubSystem: '<S51>/Fcn_T25FCCCalc' */
      /* Product: '<S52>/Product2' incorporates:
       *  Constant: '<S52>/Constant2'
       *  Constant: '<S53>/Constant'
       */
      rtb_Product2 = mul_u32_sat(constantPara.Fcap_40D_Cap,
        constantPara.DEF_CELL_NUM_PARALLEL);

      /* End of Outputs for SubSystem: '<S51>/Fcn_T25FCCCalc' */
      qY = DeltaDisChgCap_u32 -
        /*MW:operator MISRA2012:D4.1 CERT-C:INT30-C 'Justifying MISRA C rule violation'*/
        /*MW:OvSatOk*/ qY;
      if (qY > DeltaDisChgCap_u32) {
        qY = 0U;
      }

      /* Outputs for Function Call SubSystem: '<S51>/Fcn_T25FCCCalc' */
      /* Outputs for Atomic SubSystem: '<S52>/DisChgCapacity02C_LUT' */
      /* Product: '<S52>/Divide' incorporates:
       *  Constant: '<S52>/Constant3'
       *  Lookup_n-D: '<S54>/tab_Tem_Cap'
       *  Product: '<S52>/Product'
       *  Product: '<S52>/Product3'
       */
      DeltaDisChgCap_u32 = div_u32_round(rtb_Product2 * qY, mul_u32_sat
        (look1_is16lu32n31ts32D_Nho5tgyx(*DataTypeConversion3_j,
        Tab_Tem_Cap.Fcap_Tem, Tab_Tem_Cap.Fcap_Cap, 6U),
         constantPara.DEF_CELL_NUM_PARALLEL));

      /* End of Outputs for SubSystem: '<S52>/DisChgCapacity02C_LUT' */

      /* Product: '<S52>/Product1' */
      *U32_FCC = rtb_Product2 << 1;

      /* Switch: '<S55>/Switch2' incorporates:
       *  RelationalOperator: '<S55>/LowerRelop1'
       */
      if (DeltaDisChgCap_u32 <= *U32_FCC) {
        /* Product: '<S52>/Divide1' incorporates:
         *  Constant: '<S52>/Constant1'
         */
        rtb_Product2 = div_nzp_u32_round(rtb_Product2, 5U);

        /* Switch: '<S55>/Switch' incorporates:
         *  RelationalOperator: '<S55>/UpperRelop'
         */
        if (DeltaDisChgCap_u32 < rtb_Product2) {
          /* Switch: '<S55>/Switch2' */
          *U32_FCC = rtb_Product2;
        } else {
          /* Switch: '<S55>/Switch2' */
          *U32_FCC = DeltaDisChgCap_u32;
        }

        /* End of Switch: '<S55>/Switch' */
      }

      /* End of Switch: '<S55>/Switch2' */
      /* End of Outputs for SubSystem: '<S51>/Fcn_T25FCCCalc' */
      *U8_FCC_Update_Flag = constantPara.DEF_ACTIVE;
    } else {
      *U32_FCC = constantPara.DEF_U32_INVALIDVALUE -
        /*MW:operator MISRA2012:D4.1 CERT-C:INT30-C 'Justifying MISRA C rule violation'*/
        /*MW:OvSatOk*/ 10U;
      if (constantPara.DEF_U32_INVALIDVALUE - 10U >
          constantPara.DEF_U32_INVALIDVALUE) {
        *U32_FCC = 0U;
      }

      *U8_FCC_Update_Flag = constantPara.DEF_NO_ACTIVE;
    }

    /* End of Constant: '<S49>/Constant' */
  } else {
    *U32_FCC = constantPara.DEF_U32_INVALIDVALUE -
      /*MW:operator MISRA2012:D4.1 CERT-C:INT30-C 'Justifying MISRA C rule violation'*/
      /*MW:OvSatOk*/ 20U;
    if (constantPara.DEF_U32_INVALIDVALUE - 20U >
        constantPara.DEF_U32_INVALIDVALUE) {
      *U32_FCC = 0U;
    }

    *U8_FCC_Update_Flag = constantPara.DEF_NO_ACTIVE;
  }
}

/* Function for Chart: '<S126>/TSOCDispCalc' */
static void SOC_clearCorrectCnt(void)
{
  int32_T tmp;
  if (get_Vxx_cell_current() < 0) {
    if (get_Vxx_cell_current() <= MIN_int32_T) {
      tmp = MAX_int32_T;
    } else {
      tmp = -get_Vxx_cell_current();
    }
  } else {
    tmp = get_Vxx_cell_current();
  }

  if (tmp > 200) {
    SOC_DW.correctTimeCnt = 0U;
  }
}

/* Model step function */
void Fcn_BSOCCalcTask_100ms_2(void)
{
  int32_T DataTypeConversion3;
  int32_T rtb_Switch_h;
  int16_T HBSOC_1e4_s16;
  int16_T S16_BSOC_1e4_k;
  int16_T S16_PackSOC_j;

  /* RootInportFunctionCallGenerator generated from: '<Root>/Fcn_BSOCCalcTask_100ms_2' incorporates:
   *  SubSystem: '<Root>/BSOCCalc_100ms'
   */
  /* Chart: '<S1>/Schedule' incorporates:
   *  SubSystem: '<S1>/BSOCCalc'
   */
  /* Delay: '<S16>/Delay' */
  if (SOC_DW.icLoad_e) {
    SOC_DW.Delay_DSTATE_f = get_Vxx_IntgBSOC();
  }

  /* Sum: '<S16>/Add' incorporates:
   *  Delay: '<S16>/Delay'
   */
  rtb_Switch_h = get_Vxx_IntgBSOC() - SOC_DW.Delay_DSTATE_f;

  /* Abs: '<S16>/Abs' */
  if (rtb_Switch_h < 0) {
    DataTypeConversion3 = -rtb_Switch_h;
  } else {
    DataTypeConversion3 = rtb_Switch_h;
  }

  /* Switch: '<S16>/Switch' incorporates:
   *  Abs: '<S16>/Abs'
   *  Constant: '<S16>/Constant'
   *  Constant: '<S20>/Constant'
   *  RelationalOperator: '<S20>/Compare'
   */
  if (DataTypeConversion3 >= 50) {
    rtb_Switch_h = 0;
  }

  /* Product: '<S16>/Product' incorporates:
   *  Switch: '<S16>/Switch'
   */
  rtb_Switch_h *= SOC_B.Switch_b;

  /* DataTypeConversion: '<S15>/Data Type Conversion3' */
  DataTypeConversion3 = get_Vxx_cell_current();

  /* Chart: '<S15>/BSOCIntegrationCalc' incorporates:
   *  Constant: '<S25>/Constant6'
   *  Constant: '<S25>/Constant7'
   *  DataTypeConversion: '<S15>/Data Type Conversion3'
   *  DataTypeConversion: '<S25>/Data Type Conversion'
   *  Gain: '<S18>/Gain'
   *  Inport: '<Root>/Vsx_FullChargeFlag'
   *  Inport: '<Root>/Vxx_SmallCurrentRelaxTime'
   *  Inport: '<Root>/Vxx_cell_v_max'
   *  Inport: '<Root>/Vxx_cell_v_min'
   *  Inport: '<Root>/Vxx_temp_min'
   *  Product: '<S25>/Divide3'
   *  Product: '<S25>/Product3'
   *  Saturate: '<S25>/Sat_N01to1'
   */
  if (SOC_DW.temporalCounter_i1_l < 31) {
    SOC_DW.temporalCounter_i1_l++;
  }

  if (SOC_DW.is_active_c42_SOC == 0) {
    SOC_DW.is_active_c42_SOC = 1U;
    SOC_DW.is_c42_SOC = SOC_IN_Init;
    Set_S32_gPackBSOC(10 * get_Vxx_pack_bsoc_wkup());
    SOC_B.Vxx_pack_bsoc_1e5 = Get_S32_gPackBSOC();
    SOC_B.Vsx_BSOCCorrectionFlag = constantPara.DEF_NO_ACTIVE;
    SOC_B.Vxx_Corrected_tsoc = 65534U;
  } else {
    switch (SOC_DW.is_c42_SOC) {
     case SOC_IN_Correct:
      if (Get_Vsx_FullChargeFlag() == constantPara.DEF_NO_ACTIVE) {
        SOC_DW.is_c42_SOC = SOC_IN_Integration;
        SOC_DW.SmallCurrentCounter_u32 = 0U;
        SOC_B.Vsx_BSOCCorrectionFlag = constantPara.DEF_NO_ACTIVE;
        SOC_B.Vxx_Corrected_tsoc = 65534U;
        SOC_enter_internal_Integration(&rtb_Switch_h, &DataTypeConversion3);
      }
      break;

     case SOC_IN_Init:
      SOC_DW.is_c42_SOC = SOC_IN_Integration;
      SOC_DW.SmallCurrentCounter_u32 = 0U;
      SOC_B.Vsx_BSOCCorrectionFlag = constantPara.DEF_NO_ACTIVE;
      SOC_B.Vxx_Corrected_tsoc = 65534U;
      SOC_enter_internal_Integration(&rtb_Switch_h, &DataTypeConversion3);
      break;

     case SOC_IN_Integration:
      SOC_B.Vsx_BSOCCorrectionFlag = constantPara.DEF_NO_ACTIVE;
      if (Get_Vsx_FullChargeFlag() == constantPara.DEF_ACTIVE) {
        SOC_DW.is_c42_SOC = SOC_IN_Correct;
        SOC_DW.SmallCurrentCounter_u32 = 0U;
        Set_S32_gPackBSOC(100000);
        SOC_B.Vxx_pack_bsoc_1e5 = 100000;
      } else if ((SOC_DW.SmallCurrentCounter_u32 >= 179000U) ||
                 ((Get_Vxx_SmallCurrentRelaxTime() >= 3600U) &&
                  (get_Vxx_cell_current() <
                   constantPara.DEF_CELLSMALLCURRENT_LIMIT) &&
                  (get_Vxx_cell_current() >
                   -constantPara.DEF_CELLSMALLCURRENT_LIMIT))) {
        /*  [SmallCurrentCounter_u32 >= uint32(17900) ] */
        SOC_DW.temporalCounter_i1_l = 0U;
        SOC_DW.is_c42_SOC = SOC_IN_SmallCurrentCorrection;
        SOC_DW.SmallCurrentCounter_u32 = 0U;

        /* Outputs for Function Call SubSystem: '<S17>/Fcn_OCVGetBSOC' */
        HBSOC_1e4_s16 = SOC_Fcn_OCVGetBSOC(Get_Vxx_cell_v_max());
        S16_BSOC_1e4_k = SOC_Fcn_OCVGetBSOC(Get_Vxx_cell_v_min());

        /* End of Outputs for SubSystem: '<S17>/Fcn_OCVGetBSOC' */

        /* Outputs for Function Call SubSystem: '<S17>/Fcn_HLBSOCCalcPackBSOC' */
        SOC_Fcn_HLBSOCCalcPackBSOC(HBSOC_1e4_s16, S16_BSOC_1e4_k, &S16_PackSOC_j);

        /* End of Outputs for SubSystem: '<S17>/Fcn_HLBSOCCalcPackBSOC' */
        Set_S32_gPackBSOC(S16_PackSOC_j * 10);
        SOC_B.Vxx_pack_bsoc_1e5 = Get_S32_gPackBSOC();
        SOC_B.Vsx_BSOCCorrectionFlag = constantPara.DEF_ACTIVE;

        /* Outputs for Function Call SubSystem: '<S17>/Fcn_BSOCCalcTsoc' */
        /* Outputs for Atomic SubSystem: '<S24>/DisChgCapacity02C_LUT' */
        rtb_Switch_h = SOC_DisChgCapacity02C_LUT(Get_Vxx_temp_min());

        /* End of Outputs for SubSystem: '<S24>/DisChgCapacity02C_LUT' */

        /* Product: '<S25>/Divide' incorporates:
         *  Constant: '<S25>/Constant1'
         *  Constant: '<S25>/Constant2'
         *  Constant: '<S25>/Constant3'
         *  Constant: '<S25>/Constant4'
         *  Constant: '<S25>/Constant5'
         *  Constant: '<S26>/Constant'
         *  Gain: '<S25>/to1e4'
         *  Inport: '<Root>/Vxx_cell_v_max'
         *  Inport: '<Root>/Vxx_cell_v_min'
         *  Inport: '<Root>/Vxx_temp_min'
         *  Product: '<S25>/Divide1'
         *  Product: '<S25>/Divide2'
         *  Product: '<S25>/Product1'
         *  Product: '<S25>/Product2'
         *  Sum: '<S25>/Add'
         *  Sum: '<S25>/Add1'
         *  Sum: '<S25>/Sum1'
         *  Sum: '<S25>/Sum2'
         */
        rtb_Switch_h = div_s32_round((rtb_Switch_h - div_nzp_s32_round((10000 -
          S16_PackSOC_j) * (int32_T)constantPara.Fcap_25D_Cap, 10000)) * 10000,
          rtb_Switch_h - div_nzp_s32_round((10000 - constantPara.DEF_U16_DOD) *
          (int32_T)constantPara.Fcap_25D_Cap, 10000));

        /* Saturate: '<S25>/Sat_N01to1' */
        if (rtb_Switch_h > 10000) {
          rtb_Switch_h = 10000;
        } else if (rtb_Switch_h < -10000) {
          rtb_Switch_h = -10000;
        }

        HBSOC_1e4_s16 = (int16_T)div_nzp_s32_round(rtb_Switch_h *
          constantPara.DEF_U16_DOD, 10000);

        /* End of Outputs for SubSystem: '<S17>/Fcn_BSOCCalcTsoc' */
        if (HBSOC_1e4_s16 < 0) {
          HBSOC_1e4_s16 = 0;
        }

        SOC_B.Vxx_Corrected_tsoc = (uint16_T)HBSOC_1e4_s16;
      } else {
        SOC_enter_internal_Integration(&rtb_Switch_h, &DataTypeConversion3);
      }
      break;

     default:
      /* case IN_SmallCurrentCorrection: */
      SOC_B.Vsx_BSOCCorrectionFlag = constantPara.DEF_ACTIVE;
      if (SOC_DW.temporalCounter_i1_l >= 20) {
        SOC_DW.is_c42_SOC = SOC_IN_Integration;
        SOC_DW.SmallCurrentCounter_u32 = 0U;
        SOC_B.Vsx_BSOCCorrectionFlag = constantPara.DEF_NO_ACTIVE;
        SOC_B.Vxx_Corrected_tsoc = 65534U;
        SOC_enter_internal_Integration(&rtb_Switch_h, &DataTypeConversion3);
      }
      break;
    }
  }

  /* End of Chart: '<S15>/BSOCIntegrationCalc' */

  /* Update for Delay: '<S16>/Delay' */
  SOC_DW.icLoad_e = false;
  SOC_DW.Delay_DSTATE_f = get_Vxx_IntgBSOC();
  Set_Vsx_gBSOCCalcStartFlag(0U);

  /* Chart: '<S1>/Schedule' incorporates:
   *  SubSystem: '<S1>/BSOCCalc'
   */
  /* Product: '<S19>/Divide' incorporates:
   *  Constant: '<S19>/Constant'
   */
  HBSOC_1e4_s16 = (int16_T)div_nzp_s32_round(SOC_B.Vxx_pack_bsoc_1e5, 10);

  /* Saturate: '<S19>/Saturation' */
  if (HBSOC_1e4_s16 > 10000) {
    /* SignalConversion generated from: '<S1>/BSOCCalc' */
    Set_Sxx_pack_bsoc(10000);
  } else if (HBSOC_1e4_s16 < -5000) {
    /* SignalConversion generated from: '<S1>/BSOCCalc' */
    Set_Sxx_pack_bsoc(-5000);
  } else {
    /* SignalConversion generated from: '<S1>/BSOCCalc' */
    Set_Sxx_pack_bsoc(HBSOC_1e4_s16);
  }

  /* End of Saturate: '<S19>/Saturation' */

  /* SignalConversion generated from: '<S1>/BSOCCalc' */
  Set_Vsx_BSOCCorrectionFlag(SOC_B.Vsx_BSOCCorrectionFlag);

  /* End of Outputs for RootInportFunctionCallGenerator generated from: '<Root>/Fcn_BSOCCalcTask_100ms_2' */
}

/* Model step function */
void Fcn_BSOC_IntgTask_10ms(void)
{
  int32_T rtb_Gain;
  int32_T rtb_S32_PackCurrent_mA;
  int32_T rtb_temp;
  int32_T rtb_temp_m;
  int32_T tmp;
  uint32_T rtb_Add_m;
  uint16_T tmp_0;
  boolean_T rtb_Compare_h;
  boolean_T rtb_Compare_jv;

  /* RootInportFunctionCallGenerator generated from: '<Root>/Fcn_BSOC_IntgTask_10ms' incorporates:
   *  SubSystem: '<Root>/Integration_10ms'
   */
  /* Chart: '<S7>/Schedule' incorporates:
   *  SubSystem: '<S7>/Ah_Integration'
   */
  /* Abs: '<S72>/Abs' incorporates:
   *  Inport: '<Root>/Vxx_pack_current'
   */
  if (Get_Vxx_pack_current() < 0) {
    tmp = -Get_Vxx_pack_current();
  } else {
    tmp = Get_Vxx_pack_current();
  }

  /* Switch: '<S72>/Switch' incorporates:
   *  Abs: '<S72>/Abs'
   *  Constant: '<S72>/Constant'
   *  Constant: '<S72>/Constant2'
   *  Inport: '<Root>/Vxx_pack_current'
   *  RelationalOperator: '<S72>/Relational Operator'
   */
  if (tmp >= 500000) {
    rtb_S32_PackCurrent_mA = 0;
  } else {
    rtb_S32_PackCurrent_mA = Get_Vxx_pack_current();
  }

  /* End of Switch: '<S72>/Switch' */

  /* Sum: '<S76>/Add' incorporates:
   *  Constant: '<S70>/Constant1'
   *  Delay: '<S76>/Delay'
   *  Product: '<S76>/Product'
   */
  rtb_temp = constantPara.DEF_AH_INTEGRATION_STEPTIME * rtb_S32_PackCurrent_mA +
    SOC_DW.Delay_DSTATE_g;

  /* Logic: '<S76>/Logical Operator' incorporates:
   *  Constant: '<S79>/Constant'
   *  Constant: '<S80>/Constant'
   *  RelationalOperator: '<S79>/Compare'
   *  RelationalOperator: '<S80>/Compare'
   */
  rtb_Compare_h = ((rtb_temp <= -3600000) || (rtb_temp >= 3600000));

  /* Switch: '<S75>/Switch' incorporates:
   *  Constant: '<S75>/Constant'
   *  Delay: '<S75>/Delay'
   *  Delay: '<S75>/Delay1'
   */
  if (SOC_DW.Delay_DSTATE_i) {
    tmp = 0;
  } else {
    tmp = SOC_DW.Delay1_DSTATE;
  }

  /* Switch: '<S76>/Switch' incorporates:
   *  Constant: '<S76>/Constant'
   *  Constant: '<S76>/Constant1'
   *  Product: '<S76>/Divide'
   */
  if (rtb_Compare_h) {
    rtb_Gain = rtb_temp / 3600000;
  } else {
    rtb_Gain = 0;
  }

  /* Sum: '<S75>/Add' incorporates:
   *  Switch: '<S75>/Switch'
   *  Switch: '<S76>/Switch'
   */
  rtb_Gain += tmp;

  /* DataTypeConversion: '<S74>/Data Type Conversion1' incorporates:
   *  Constant: '<S74>/DisChgCapacity_T25R02'
   */
  rtb_Add_m = constantPara.Fcap_25D_Cap;
  if (constantPara.Fcap_25D_Cap > 2147483647U) {
    rtb_Add_m = 2147483647U;
  }

  /* Saturate: '<S74>/Saturation' */
  if (get_Vxx_pack_soh() > 10000) {
    tmp_0 = 10000U;
  } else if (get_Vxx_pack_soh() < 3000) {
    tmp_0 = 3000U;
  } else {
    tmp_0 = get_Vxx_pack_soh();
  }

  /* DataTypeConversion: '<S74>/Data Type Conversion' incorporates:
   *  Constant: '<S74>/Constant'
   *  Constant: '<S74>/Constant1'
   *  Constant: '<S74>/Constant2'
   *  DataTypeConversion: '<S74>/Data Type Conversion1'
   *  Product: '<S74>/Divide'
   *  Product: '<S74>/Divide1'
   *  Product: '<S74>/Product1'
   *  Product: '<S74>/Product2'
   *  Product: '<S74>/Product3'
   *  Saturate: '<S74>/Saturation'
   */
  Set_Vxx_IntgBSOC(div_s32_round(rtb_Gain * 10000, div_nzp_s32_round((int32_T)
    rtb_Add_m * tmp_0 * constantPara.DEF_CELL_NUM_PARALLEL, 10000)));

  /* Switch: '<S76>/Switch1' */
  if (rtb_Compare_h) {
    /* Update for Delay: '<S76>/Delay' incorporates:
     *  Math: '<S76>/Math Function'
     */
    SOC_DW.Delay_DSTATE_g = rtb_temp - 3600000 * div_s32(rtb_temp, 3600000);
  } else {
    /* Update for Delay: '<S76>/Delay' */
    SOC_DW.Delay_DSTATE_g = rtb_temp;
  }

  /* End of Switch: '<S76>/Switch1' */

  /* Switch: '<S71>/Switch' incorporates:
   *  Constant: '<S71>/Constant2'
   */
  if (rtb_S32_PackCurrent_mA >= 0) {
    tmp = rtb_S32_PackCurrent_mA;
  } else {
    tmp = 0;
  }

  /* Sum: '<S83>/Add' incorporates:
   *  Constant: '<S71>/Constant1'
   *  Delay: '<S83>/Delay'
   *  Product: '<S83>/Product'
   *  Switch: '<S71>/Switch'
   */
  rtb_temp = constantPara.DEF_AH_INTEGRATION_STEPTIME * tmp +
    SOC_DW.Delay_DSTATE_c;

  /* RelationalOperator: '<S87>/Compare' incorporates:
   *  Constant: '<S87>/Constant'
   */
  rtb_Compare_h = (rtb_temp >= 3600000);

  /* Switch: '<S71>/Switch1' incorporates:
   *  Constant: '<S71>/Constant9'
   */
  if (rtb_S32_PackCurrent_mA >= 0) {
    tmp = 0;
  } else {
    tmp = rtb_S32_PackCurrent_mA;
  }

  /* Sum: '<S84>/Add' incorporates:
   *  Constant: '<S71>/Constant5'
   *  Delay: '<S84>/Delay'
   *  Gain: '<S71>/Gain'
   *  Product: '<S84>/Product'
   *  Switch: '<S71>/Switch1'
   */
  rtb_temp_m = constantPara.DEF_AH_INTEGRATION_STEPTIME * -tmp +
    SOC_DW.Delay_DSTATE_e;

  /* RelationalOperator: '<S88>/Compare' incorporates:
   *  Constant: '<S88>/Constant'
   */
  rtb_Compare_jv = (rtb_temp_m >= 3600000);

  /* Switch: '<S83>/Switch' incorporates:
   *  Constant: '<S83>/Constant'
   *  Constant: '<S83>/Constant1'
   *  Product: '<S83>/Divide'
   */
  if (rtb_Compare_h) {
    tmp = rtb_temp / 3600000;
  } else {
    tmp = 0;
  }

  /* Sum: '<S81>/Add' incorporates:
   *  DataTypeConversion: '<S71>/Data Type Conversion'
   *  Delay: '<S81>/Delay1'
   *  Switch: '<S83>/Switch'
   */
  rtb_Add_m = (uint32_T)tmp + SOC_DW.Delay1_DSTATE_e;

  /* Switch: '<S81>/Switch' incorporates:
   *  Constant: '<S85>/Constant'
   *  RelationalOperator: '<S85>/Compare'
   */
  if (rtb_Add_m >= 4294967293U) {
    /* Switch: '<S81>/Switch' incorporates:
     *  Constant: '<S81>/Constant'
     */
    Set_Vxx_PackChgIntgCap(0U);
  } else {
    /* Switch: '<S81>/Switch' */
    Set_Vxx_PackChgIntgCap(rtb_Add_m);
  }

  /* End of Switch: '<S81>/Switch' */

  /* Switch: '<S84>/Switch' incorporates:
   *  Constant: '<S84>/Constant'
   *  Constant: '<S84>/Constant1'
   *  Product: '<S84>/Divide'
   */
  if (rtb_Compare_jv) {
    tmp = rtb_temp_m / 3600000;
  } else {
    tmp = 0;
  }

  /* Sum: '<S82>/Add' incorporates:
   *  DataTypeConversion: '<S71>/Data Type Conversion1'
   *  Delay: '<S82>/Delay1'
   *  Switch: '<S84>/Switch'
   */
  rtb_Add_m = (uint32_T)tmp + SOC_DW.Delay1_DSTATE_g;

  /* Switch: '<S82>/Switch' incorporates:
   *  Constant: '<S86>/Constant'
   *  RelationalOperator: '<S86>/Compare'
   */
  if (rtb_Add_m >= 4294967293U) {
    /* Switch: '<S82>/Switch' incorporates:
     *  Constant: '<S82>/Constant'
     */
    Set_Vxx_PackDisChgIntgCap(0U);
  } else {
    /* Switch: '<S82>/Switch' */
    Set_Vxx_PackDisChgIntgCap(rtb_Add_m);
  }

  /* End of Switch: '<S82>/Switch' */

  /* Switch: '<S83>/Switch1' */
  if (rtb_Compare_h) {
    /* Update for Delay: '<S83>/Delay' incorporates:
     *  Math: '<S83>/Math Function'
     */
    SOC_DW.Delay_DSTATE_c = rtb_temp - 3600000 * div_s32(rtb_temp, 3600000);
  } else {
    /* Update for Delay: '<S83>/Delay' */
    SOC_DW.Delay_DSTATE_c = rtb_temp;
  }

  /* End of Switch: '<S83>/Switch1' */

  /* Switch: '<S84>/Switch1' */
  if (rtb_Compare_jv) {
    /* Update for Delay: '<S84>/Delay' incorporates:
     *  Math: '<S84>/Math Function'
     */
    SOC_DW.Delay_DSTATE_e = rtb_temp_m - 3600000 * div_s32(rtb_temp_m, 3600000);
  } else {
    /* Update for Delay: '<S84>/Delay' */
    SOC_DW.Delay_DSTATE_e = rtb_temp_m;
  }

  /* End of Switch: '<S84>/Switch1' */

  /* Product: '<S73>/Divide1' incorporates:
   *  Constant: '<S73>/Constant1'
   */
  Set_Vxx_cell_current(div_s32_round(rtb_S32_PackCurrent_mA,
    constantPara.DEF_CELL_NUM_PARALLEL));

  /* Update for Delay: '<S75>/Delay' incorporates:
   *  Constant: '<S77>/Constant'
   *  Constant: '<S78>/Constant'
   *  Logic: '<S75>/Logical Operator'
   *  RelationalOperator: '<S77>/Compare'
   *  RelationalOperator: '<S78>/Compare'
   */
  SOC_DW.Delay_DSTATE_i = ((rtb_Gain > 150000) || (rtb_Gain < -150000));

  /* Update for Delay: '<S75>/Delay1' */
  SOC_DW.Delay1_DSTATE = rtb_Gain;

  /* Update for Delay: '<S81>/Delay1' */
  SOC_DW.Delay1_DSTATE_e = get_Vxx_PackChgIntgCap();

  /* Update for Delay: '<S82>/Delay1' */
  SOC_DW.Delay1_DSTATE_g = get_Vxx_PackDisChgIntgCap();
  Set_Vsx_gBSOCIntgStartFlag(1U);

  /* End of Outputs for RootInportFunctionCallGenerator generated from: '<Root>/Fcn_BSOC_IntgTask_10ms' */
}

/* Model step function */
void Fcn_CycNumCalcTask_100ms_6(void)
{
  int32_T rtb_Abs_b;
  uint32_T qY;

  /* RootInportFunctionCallGenerator generated from: '<Root>/Fcn_CycNumCalcTask_100ms_1' incorporates:
   *  SubSystem: '<Root>/CycNumCalc_100ms1'
   */
  /* Chart: '<S2>/Schedule' incorporates:
   *  SubSystem: '<S2>/CycNumCalc'
   */
  /* Delay: '<S33>/Delay' */
  if (SOC_DW.icLoad_p) {
    SOC_DW.Delay_DSTATE_b = get_Vxx_tsoc_disp_wkup();
  }

  /* Sum: '<S33>/Add' incorporates:
   *  DataTypeConversion: '<S33>/Data Type Conversion'
   *  Delay: '<S33>/Delay'
   */
  rtb_Abs_b = get_Sxx_tsoc_disp() - SOC_DW.Delay_DSTATE_b;

  /* Abs: '<S33>/Abs' */
  if (rtb_Abs_b < 0) {
    rtb_Abs_b = -rtb_Abs_b;
  }

  /* End of Abs: '<S33>/Abs' */

  /* Switch: '<S33>/Switch' incorporates:
   *  Constant: '<S33>/Constant'
   *  Constant: '<S34>/Constant'
   *  RelationalOperator: '<S34>/Compare'
   */
  if (rtb_Abs_b >= 500) {
    rtb_Abs_b = 0;
  }

  /* End of Switch: '<S33>/Switch' */

  /* Chart: '<S31>/CycNumCalc' */
  if (SOC_DW.is_active_c7_SOC == 0) {
    SOC_DW.is_active_c7_SOC = 1U;
    SOC_DW.is_c7_SOC = SOC_IN_Init;
    Set_U32_gHisSumCycNum(SOC_B.Vxx_HisSumCycNum_wkup);

    /* SignalConversion generated from: '<S2>/CycNumCalc' */
    Set_Sxx_HisSumCycNum(Get_U32_gHisSumCycNum());
    SOC_B.Sxx_delta_tsoc_disp = SOC_B.Vxx_delta_tsoc_disp_wkup;
  } else if (SOC_DW.is_c7_SOC == SOC_IN_CycNumCalc) {
    rtb_Abs_b += SOC_B.Sxx_delta_tsoc_disp;
    if (rtb_Abs_b < 0) {
      rtb_Abs_b = 0;
    } else if (rtb_Abs_b > 65535) {
      rtb_Abs_b = 65535;
    }

    SOC_B.Sxx_delta_tsoc_disp = (uint16_T)rtb_Abs_b;
    if (SOC_B.Sxx_delta_tsoc_disp >= 20000) {
      SOC_B.Sxx_delta_tsoc_disp = 0U;
      qY = Get_U32_gHisSumCycNum() + /*MW:OvSatOk*/ 1U;
      if (Get_U32_gHisSumCycNum() + 1U < Get_U32_gHisSumCycNum()) {
        qY = MAX_uint32_T;
      }

      Set_U32_gHisSumCycNum(qY);
    }

    /* SignalConversion generated from: '<S2>/CycNumCalc' */
    Set_Sxx_HisSumCycNum(Get_U32_gHisSumCycNum());
  } else {
    /* case IN_Init: */
    SOC_DW.is_c7_SOC = SOC_IN_CycNumCalc;
    rtb_Abs_b += SOC_B.Sxx_delta_tsoc_disp;
    if (rtb_Abs_b < 0) {
      rtb_Abs_b = 0;
    } else if (rtb_Abs_b > 65535) {
      rtb_Abs_b = 65535;
    }

    SOC_B.Sxx_delta_tsoc_disp = (uint16_T)rtb_Abs_b;
    if (SOC_B.Sxx_delta_tsoc_disp >= 20000) {
      SOC_B.Sxx_delta_tsoc_disp = 0U;
      qY = Get_U32_gHisSumCycNum() + /*MW:OvSatOk*/ 1U;
      if (Get_U32_gHisSumCycNum() + 1U < Get_U32_gHisSumCycNum()) {
        qY = MAX_uint32_T;
      }

      Set_U32_gHisSumCycNum(qY);
    }

    /* SignalConversion generated from: '<S2>/CycNumCalc' */
    Set_Sxx_HisSumCycNum(Get_U32_gHisSumCycNum());
  }

  /* End of Chart: '<S31>/CycNumCalc' */

  /* Update for Delay: '<S33>/Delay' incorporates:
   *  DataTypeConversion: '<S33>/Data Type Conversion'
   */
  SOC_DW.icLoad_p = false;
  SOC_DW.Delay_DSTATE_b = get_Sxx_tsoc_disp();
  Set_Vsx_gCycNumCalcStartFlag(0U);

  /* SignalConversion generated from: '<S2>/CycNumCalc' */
  Set_Sxx_delta_tsoc_disp(SOC_B.Sxx_delta_tsoc_disp);

  /* End of Outputs for RootInportFunctionCallGenerator generated from: '<Root>/Fcn_CycNumCalcTask_100ms_1' */
}

/* Model step function */
void Fcn_DataStoreNVMTask_1s_7(void)
{
  uint8_T Vsx_NVMStoreFlag;

  /* RootInportFunctionCallGenerator generated from: '<Root>/Fcn_DataStoreNVMTask_1s_7' incorporates:
   *  SubSystem: '<Root>/DataStoreNVM_1s'
   */
  /* Chart: '<S3>/Schedule' incorporates:
   *  SubSystem: '<S3>/ResTimeCalc'
   */
  /* Chart: '<S35>/DataStoreNVM' */
  if (SOC_DW.is_active_c36_SOC == 0) {
    SOC_DW.is_active_c36_SOC = 1U;
    SOC_DW.is_c36_SOC = SOC_IN_Init;
    SOC_DW.TSOC_disp_Mark_u16 = get_Sxx_tsoc_disp();
    SOC_DW.PackBSOC_Mark_s16 = get_Sxx_pack_bsoc();
    Vsx_NVMStoreFlag = constantPara.DEF_NO_ACTIVE;
  } else if (SOC_DW.is_c36_SOC == SOC_IN_CycleSave) {
    SOC_enter_internal_CycleSave(&Vsx_NVMStoreFlag);
  } else {
    /* case IN_Init: */
    SOC_DW.is_c36_SOC = SOC_IN_CycleSave;
    SOC_enter_internal_CycleSave(&Vsx_NVMStoreFlag);
  }

  /* End of Chart: '<S35>/DataStoreNVM' */
  Set_Vsx_gDataStoreTaskStartFlag(0U);

  /* SignalConversion generated from: '<S3>/ResTimeCalc' */
  Set_Vsx_NVMStoreFlag(Vsx_NVMStoreFlag);

  /* End of Outputs for RootInportFunctionCallGenerator generated from: '<Root>/Fcn_DataStoreNVMTask_1s_7' */
}

/* Model step function */
void Fcn_EDVCorrectionTask_100ms_5(void)
{
  int32_T S32_maxV;
  int32_T S32_minV;
  uint16_T Vxx_Cell_VCalc;
  uint16_T Vxx_EDV_thr;
  uint8_T Vxx_IntgRate_1e1_p;
  uint8_T rtb_Switch_gu;

  /* RootInportFunctionCallGenerator generated from: '<Root>/Fcn_EDVCorrectionTask_100ms_5' incorporates:
   *  SubSystem: '<Root>/EDVCorrection_100ms'
   */
  /* Chart: '<S4>/Schedule' incorporates:
   *  SubSystem: '<S4>/EDVCorrection'
   */
  /* Chart: '<S41>/CellCVFusion' incorporates:
   *  Inport: '<Root>/Vxx_cell_v_max'
   *  Inport: '<Root>/Vxx_cell_v_min'
   */
  if (Get_Vxx_cell_v_max() >= Get_Vxx_cell_v_min()) {
    S32_maxV = Get_Vxx_cell_v_max();
    S32_minV = Get_Vxx_cell_v_min();
  } else {
    S32_maxV = Get_Vxx_cell_v_min();
    S32_minV = Get_Vxx_cell_v_max();
  }

  if (S32_maxV - S32_minV >= ((uint16_T)DEF_CELL_VH_THR) - ((uint16_T)
       DEF_CELL_VL_THR)) {
    Vxx_Cell_VCalc = ((uint16_T)DEF_CELL_VL_THR);
  } else if (S32_minV < ((uint16_T)DEF_CELL_VL_THR)) {
    Vxx_Cell_VCalc = (uint16_T)S32_minV;
  } else {
    S32_maxV = div_s32_sat(mul_s32_sat(((uint16_T)DEF_CELL_VH_THR) - ((uint16_T)
      DEF_CELL_VL_THR), S32_minV - ((uint16_T)DEF_CELL_VL_THR)), ((((uint16_T)
      DEF_CELL_VH_THR) - ((uint16_T)DEF_CELL_VL_THR)) - S32_maxV) + S32_minV);
    if (S32_maxV > MAX_int32_T - ((uint16_T)DEF_CELL_VL_THR)) {
      S32_maxV = MAX_int32_T;
    } else {
      S32_maxV += ((uint16_T)DEF_CELL_VL_THR);
    }

    if (S32_maxV < 0) {
      S32_maxV = 0;
    } else if (S32_maxV > 65535) {
      S32_maxV = 65535;
    }

    Vxx_Cell_VCalc = (uint16_T)S32_maxV;
  }

  /* End of Chart: '<S41>/CellCVFusion' */

  /* Abs: '<S44>/Abs' */
  if (get_Vxx_cell_current() < 0) {
    S32_maxV = -get_Vxx_cell_current();
  } else {
    S32_maxV = get_Vxx_cell_current();
  }

  /* End of Abs: '<S44>/Abs' */

  /* Lookup_n-D: '<S44>/tab_30_Cur_Tem_EDV' incorporates:
   *  Abs: '<S44>/Abs'
   *  Inport: '<Root>/Vxx_temp_min'
   */
  Vxx_EDV_thr = look2_is16s32lu32n16tu_stXCSt1i(Get_Vxx_temp_min(), S32_maxV,
    Tab_30_Cur_Tem_EDV.Fedv_All_Tem, Tab_30_Cur_Tem_EDV.Fedv_All_Cur,
    Tab_30_Cur_Tem_EDV.Fedv_30_EDV, SOC_ConstP.tab_30_Cur_Tem_EDV_maxIndex, 6U);

  /* Chart: '<S41>/EDVCorrection' incorporates:
   *  Constant: '<S41>/Constant'
   *  Constant: '<S41>/Constant1'
   *  Inport: '<Root>/Vxx_temp_min'
   */
  if (SOC_DW.is_active_c18_SOC == 0) {
    SOC_DW.is_active_c18_SOC = 1U;
    SOC_DW.is_c18_SOC = SOC_IN_WaitCorrection;
    Vxx_IntgRate_1e1_p = 10U;
    SOC_B.Vxx_CV_Est = Vxx_Cell_VCalc;
  } else {
    switch (SOC_DW.is_c18_SOC) {
     case SOC_IN_EDVCorrection:
      if ((get_Vxx_cell_current() > 0) || (Vxx_Cell_VCalc > Vxx_EDV_thr) ||
          ((Get_Vxx_temp_min() < constantPara.Fmdl_EDV_Temp_Thr) &&
           (get_Vxx_cell_current() < constantPara.Fmdl_EDV_Cur_Thr - 50))) {
        SOC_DW.is_c18_SOC = SOC_IN_WaitCorrection;
        Vxx_IntgRate_1e1_p = 10U;
        SOC_B.Vxx_CV_Est = Vxx_Cell_VCalc;
      } else {
        /* Outputs for Function Call SubSystem: '<S43>/Fcn_EDV_LUT' */
        SOC_B.Vxx_CV_Est = SOC_Fcn_EDV_LUT(get_Vxx_pack_tsoc(),
          get_Vxx_cell_current(), Get_Vxx_temp_min());

        /* End of Outputs for SubSystem: '<S43>/Fcn_EDV_LUT' */

        /* Outputs for Function Call SubSystem: '<S43>/Fcn_Calc_IntgRate' */
        Vxx_IntgRate_1e1_p = SOC_Fcn_Calc_IntgRate(Vxx_Cell_VCalc,
          SOC_B.Vxx_CV_Est, Get_Vxx_temp_min());

        /* End of Outputs for SubSystem: '<S43>/Fcn_Calc_IntgRate' */
      }
      break;

     case SOC_IN_EndOfCharge:
      if ((Vxx_Cell_VCalc < 3950) || (get_Vxx_cell_current() < 0)) {
        SOC_DW.is_c18_SOC = SOC_IN_WaitCorrection;
        Vxx_IntgRate_1e1_p = 10U;
        SOC_B.Vxx_CV_Est = Vxx_Cell_VCalc;
      } else {
        SOC_enter_internal_EndOfCharge(&Vxx_IntgRate_1e1_p, &Vxx_Cell_VCalc);
      }
      break;

     default:
      /* case IN_WaitCorrection: */
      if ((get_Vxx_cell_current() <= 0) && (Vxx_Cell_VCalc <= Vxx_EDV_thr)) {
        if ((Get_Vxx_temp_min() >= constantPara.Fmdl_EDV_Temp_Thr) ||
            (get_Vxx_cell_current() >= constantPara.Fmdl_EDV_Cur_Thr)) {
          SOC_DW.is_c18_SOC = SOC_IN_EDVCorrection;

          /* Outputs for Function Call SubSystem: '<S43>/Fcn_EDV_LUT' */
          SOC_B.Vxx_CV_Est = SOC_Fcn_EDV_LUT(get_Vxx_pack_tsoc(),
            get_Vxx_cell_current(), Get_Vxx_temp_min());

          /* End of Outputs for SubSystem: '<S43>/Fcn_EDV_LUT' */

          /* Outputs for Function Call SubSystem: '<S43>/Fcn_Calc_IntgRate' */
          Vxx_IntgRate_1e1_p = SOC_Fcn_Calc_IntgRate(Vxx_Cell_VCalc,
            SOC_B.Vxx_CV_Est, Get_Vxx_temp_min());

          /* End of Outputs for SubSystem: '<S43>/Fcn_Calc_IntgRate' */
        } else {
          SOC_DW.is_c18_SOC = SOC_IN_WaitCorrection;
          Vxx_IntgRate_1e1_p = 10U;
          SOC_B.Vxx_CV_Est = Vxx_Cell_VCalc;
        }
      } else if ((Vxx_Cell_VCalc > 4000) && (get_Vxx_cell_current() > 0)) {
        SOC_DW.is_c18_SOC = SOC_IN_EndOfCharge;
        SOC_DW.cnt_50s = 0U;
        SOC_DW.cnt_state = 0U;
        SOC_DW.cv_now = Vxx_Cell_VCalc;
        SOC_DW.cvChgCnt = 0U;
        SOC_DW.OCVend = 4191;
        SOC_enter_internal_EndOfCharge(&Vxx_IntgRate_1e1_p, &Vxx_Cell_VCalc);
      } else {
        Vxx_IntgRate_1e1_p = 10U;
        SOC_B.Vxx_CV_Est = Vxx_Cell_VCalc;
      }
      break;
    }
  }

  /* End of Chart: '<S41>/EDVCorrection' */

  /* Switch: '<S44>/Switch' incorporates:
   *  Abs: '<S44>/Abs'
   *  Constant: '<S44>/Constant'
   *  Inport: '<Root>/Vxx_temp_min'
   *  Lookup_n-D: '<S44>/tab_Cur_Tem_Ratethr'
   */
  if (get_Vxx_cell_current() > 0) {
    rtb_Switch_gu = 100U;
  } else {
    rtb_Switch_gu = look2_is32s16lu32tu8_binfcae(S32_maxV, Get_Vxx_temp_min(),
      Tab_Cur_Tem_Ratethr.Frat_1_Cur, Tab_Cur_Tem_Ratethr.Frat_1_Tem,
      Tab_Cur_Tem_Ratethr.Frat_1_Rate, SOC_ConstP.tab_Cur_Tem_Ratethr_maxIndex,
      5U);
  }

  /* End of Switch: '<S44>/Switch' */

  /* Switch: '<S41>/Switch' incorporates:
   *  RelationalOperator: '<S41>/Relational Operator'
   */
  if (rtb_Switch_gu <= Vxx_IntgRate_1e1_p) {
    /* Switch: '<S41>/Switch' */
    SOC_B.Switch_b = rtb_Switch_gu;
  } else {
    /* Switch: '<S41>/Switch' */
    SOC_B.Switch_b = Vxx_IntgRate_1e1_p;
  }

  /* End of Switch: '<S41>/Switch' */
  Set_Vsx_gEDVCorrectionStartFlag(0U);

  /* SignalConversion generated from: '<S4>/EDVCorrection' */
  Set_Vxx_CV_Est(SOC_B.Vxx_CV_Est);

  /* End of Outputs for RootInportFunctionCallGenerator generated from: '<Root>/Fcn_EDVCorrectionTask_100ms_5' */
}

/* Model step function */
void Fcn_FCCCalcTask_1s_3(void)
{
  int16_T DataTypeConversion3_j;

  /* RootInportFunctionCallGenerator generated from: '<Root>/Fcn_FCCCalcTask_1s_3' incorporates:
   *  SubSystem: '<Root>/FCCCalc_1s'
   */
  /* Chart: '<S5>/Schedule' incorporates:
   *  SubSystem: '<S5>/FCCCalc'
   */
  /* DataTypeConversion: '<S49>/Data Type Conversion3' incorporates:
   *  Inport: '<Root>/Vxx_temp_min'
   */
  DataTypeConversion3_j = Get_Vxx_temp_min();

  /* Chart: '<S49>/FCCCalc' incorporates:
   *  Inport: '<Root>/Vsx_FullChargeFlag'
   *  Inport: '<Root>/Vsx_FullDischargeFlag'
   */
  if (SOC_DW.temporalCounter_i1_m < 31) {
    SOC_DW.temporalCounter_i1_m++;
  }

  if (SOC_DW.is_active_c33_SOC == 0) {
    SOC_DW.is_active_c33_SOC = 1U;
    SOC_DW.is_c33_SOC = SOC_IN_Idle;
    SOC_B.Vsx_Fcc_update_flag = constantPara.DEF_NO_ACTIVE;
    SOC_B.Vxx_Update_FCC = constantPara.DEF_U32_INVALIDVALUE;
    SOC_DW.WaitFcc_Cnt_u32 = 0U;
  } else {
    switch (SOC_DW.is_c33_SOC) {
     case SOC_IN_FccCalc:
      if (SOC_DW.temporalCounter_i1_m >= 20) {
        SOC_DW.is_c33_SOC = SOC_IN_Idle;
        SOC_B.Vsx_Fcc_update_flag = constantPara.DEF_NO_ACTIVE;
        SOC_B.Vxx_Update_FCC = constantPara.DEF_U32_INVALIDVALUE;
        SOC_DW.WaitFcc_Cnt_u32 = 0U;
      }
      break;

     case SOC_IN_Idle:
      if (Get_Vsx_FullChargeFlag() == constantPara.DEF_ACTIVE) {
        SOC_DW.is_c33_SOC = SOC_IN_WaitFccCalc;
        SOC_DW.WaitFcc_Cnt_u32 = 0U;
        SOC_B.Vxx_Update_FCC = constantPara.DEF_U32_INVALIDVALUE -
          /*MW:operator MISRA2012:D4.1 CERT-C:INT30-C 'Justifying MISRA C rule violation'*/
          /*MW:OvSatOk*/ 30U;
        if (constantPara.DEF_U32_INVALIDVALUE - 30U >
            constantPara.DEF_U32_INVALIDVALUE) {
          SOC_B.Vxx_Update_FCC = 0U;
        }

        SOC_DW.FCC_PackHisChgCap_u32 = get_Sxx_HisChgSumCap();
        SOC_DW.FCC_PackHisDisChgCap_u32 = get_Sxx_HisDisChgSumCap();
      }
      break;

     default:
      /* case IN_WaitFccCalc: */
      if (Get_Vsx_FullDischargeFlag() == constantPara.DEF_ACTIVE) {
        SOC_DW.temporalCounter_i1_m = 0U;
        SOC_DW.is_c33_SOC = SOC_IN_FccCalc;
        SOC_Fcn_CalcFullDischgCap(SOC_DW.FCC_PackHisChgCap_u32,
          SOC_DW.FCC_PackHisDisChgCap_u32, get_Sxx_HisChgSumCap(),
          get_Sxx_HisDisChgSumCap(), &DataTypeConversion3_j,
          &SOC_B.Vxx_Update_FCC, &SOC_B.Vsx_Fcc_update_flag);

        /*  等待时间大于12小时 */
      } else if (SOC_DW.WaitFcc_Cnt_u32 >= 43200U) {
        SOC_DW.is_c33_SOC = SOC_IN_Idle;
        SOC_B.Vsx_Fcc_update_flag = constantPara.DEF_NO_ACTIVE;
        SOC_B.Vxx_Update_FCC = constantPara.DEF_U32_INVALIDVALUE;
        SOC_DW.WaitFcc_Cnt_u32 = 0U;
      } else if (Get_Vsx_FullChargeFlag() == constantPara.DEF_ACTIVE) {
        SOC_DW.is_c33_SOC = SOC_IN_WaitFccCalc;
        SOC_DW.WaitFcc_Cnt_u32 = 0U;
        SOC_B.Vxx_Update_FCC = constantPara.DEF_U32_INVALIDVALUE -
          /*MW:operator MISRA2012:D4.1 CERT-C:INT30-C 'Justifying MISRA C rule violation'*/
          /*MW:OvSatOk*/ 30U;
        if (constantPara.DEF_U32_INVALIDVALUE - 30U >
            constantPara.DEF_U32_INVALIDVALUE) {
          SOC_B.Vxx_Update_FCC = 0U;
        }

        SOC_DW.FCC_PackHisChgCap_u32 = get_Sxx_HisChgSumCap();
        SOC_DW.FCC_PackHisDisChgCap_u32 = get_Sxx_HisDisChgSumCap();
      } else {
        SOC_DW.WaitFcc_Cnt_u32++;
      }
      break;
    }
  }

  /* End of Chart: '<S49>/FCCCalc' */
  Set_Vsx_gFCCCalcStartFlag(0U);

  /* SignalConversion generated from: '<S5>/FCCCalc' */
  Set_Vsx_Fcc_update_flag(SOC_B.Vxx_Update_FCC);

  /* End of Outputs for RootInportFunctionCallGenerator generated from: '<Root>/Fcn_FCCCalcTask_1s_3' */
}

/* Model step function */
void Fcn_HisCapCalcTask_100ms_1(void)
{
  uint32_T rtb_Add;

  /* RootInportFunctionCallGenerator generated from: '<Root>/Fcn_HisCapCalcTask_100ms_1' incorporates:
   *  SubSystem: '<Root>/HistoryCapacityCalc_100ms'
   */
  /* Chart: '<S6>/Schedule' incorporates:
   *  SubSystem: '<S6>/HisSumCapCalc'
   */
  /* Sum: '<S59>/Add' incorporates:
   *  Delay: '<S59>/Delay'
   */
  rtb_Add = get_Vxx_PackChgIntgCap() -
    /*MW:operator MISRA2012:D4.1 CERT-C:INT30-C 'Justifying MISRA C rule violation'*/
    /*MW:OvSatOk*/ SOC_DW.Delay_DSTATE_j;
  if (rtb_Add > get_Vxx_PackChgIntgCap()) {
    rtb_Add = 0U;
  }

  /* Chart: '<S61>/Integration' incorporates:
   *  Switch: '<S59>/Switch'
   */
  if (SOC_DW.is_active_c1_SOC == 0) {
    SOC_DW.is_active_c1_SOC = 1U;
    SOC_DW.is_c1_SOC = SOC_IN_Init_f;
    Set_U32_gPackHisChgCap(SOC_B.Vxx_HisChgSumCap_wkup);

    /* SignalConversion generated from: '<S6>/HisSumCapCalc' */
    Set_Sxx_HisChgSumCap(Get_U32_gPackHisChgCap());
  } else if (SOC_DW.is_c1_SOC == SOC_IN_Init_f) {
    SOC_DW.is_c1_SOC = SOC_IN_Integration_b;

    /* Switch: '<S59>/Switch' incorporates:
     *  Constant: '<S59>/Constant'
     *  Constant: '<S63>/Constant'
     *  RelationalOperator: '<S63>/Compare'
     *  Sum: '<S59>/Add'
     */
    if (rtb_Add >= 20U) {
      rtb_Add = 0U;
    }

    rtb_Add += /*MW:OvSatOk*/ Get_U32_gPackHisChgCap();
    if (rtb_Add < Get_U32_gPackHisChgCap()) {
      rtb_Add = MAX_uint32_T;
    }

    Set_U32_gPackHisChgCap(rtb_Add);

    /* SignalConversion generated from: '<S6>/HisSumCapCalc' incorporates:
     *  Switch: '<S59>/Switch'
     */
    Set_Sxx_HisChgSumCap(Get_U32_gPackHisChgCap());
  } else {
    /* Switch: '<S59>/Switch' incorporates:
     *  Constant: '<S59>/Constant'
     *  Constant: '<S63>/Constant'
     *  RelationalOperator: '<S63>/Compare'
     *  Sum: '<S59>/Add'
     */
    /* case IN_Integration: */
    if (rtb_Add >= 20U) {
      rtb_Add = 0U;
    }

    rtb_Add += /*MW:OvSatOk*/ Get_U32_gPackHisChgCap();
    if (rtb_Add < Get_U32_gPackHisChgCap()) {
      rtb_Add = MAX_uint32_T;
    }

    Set_U32_gPackHisChgCap(rtb_Add);

    /* SignalConversion generated from: '<S6>/HisSumCapCalc' incorporates:
     *  Switch: '<S59>/Switch'
     */
    Set_Sxx_HisChgSumCap(Get_U32_gPackHisChgCap());
  }

  /* End of Chart: '<S61>/Integration' */

  /* Sum: '<S60>/Add' incorporates:
   *  Delay: '<S60>/Delay'
   */
  rtb_Add = get_Vxx_PackDisChgIntgCap() - SOC_DW.Delay_DSTATE_ja;

  /* Chart: '<S62>/Integration' incorporates:
   *  Switch: '<S60>/Switch'
   */
  if (SOC_DW.is_active_c3_SOC == 0) {
    SOC_DW.is_active_c3_SOC = 1U;
    SOC_DW.is_c3_SOC = SOC_IN_Init_f;
    Set_U32_gPackHisDisChgCap(SOC_B.Vxx_HisDisChgSumCap_wkup);

    /* SignalConversion generated from: '<S6>/HisSumCapCalc' */
    Set_Sxx_HisDisChgSumCap(Get_U32_gPackHisDisChgCap());
  } else if (SOC_DW.is_c3_SOC == SOC_IN_Init_f) {
    SOC_DW.is_c3_SOC = SOC_IN_Integration_b;

    /* Switch: '<S60>/Switch' incorporates:
     *  Constant: '<S60>/Constant'
     *  Constant: '<S64>/Constant'
     *  RelationalOperator: '<S64>/Compare'
     */
    if (rtb_Add >= 20U) {
      rtb_Add = 0U;
    }

    rtb_Add += /*MW:OvSatOk*/ Get_U32_gPackHisDisChgCap();
    if (rtb_Add < Get_U32_gPackHisDisChgCap()) {
      rtb_Add = MAX_uint32_T;
    }

    Set_U32_gPackHisDisChgCap(rtb_Add);

    /* SignalConversion generated from: '<S6>/HisSumCapCalc' incorporates:
     *  Switch: '<S60>/Switch'
     */
    Set_Sxx_HisDisChgSumCap(Get_U32_gPackHisDisChgCap());
  } else {
    /* Switch: '<S60>/Switch' incorporates:
     *  Constant: '<S60>/Constant'
     *  Constant: '<S64>/Constant'
     *  RelationalOperator: '<S64>/Compare'
     */
    /* case IN_Integration: */
    if (rtb_Add >= 20U) {
      rtb_Add = 0U;
    }

    rtb_Add += /*MW:OvSatOk*/ Get_U32_gPackHisDisChgCap();
    if (rtb_Add < Get_U32_gPackHisDisChgCap()) {
      rtb_Add = MAX_uint32_T;
    }

    Set_U32_gPackHisDisChgCap(rtb_Add);

    /* SignalConversion generated from: '<S6>/HisSumCapCalc' incorporates:
     *  Switch: '<S60>/Switch'
     */
    Set_Sxx_HisDisChgSumCap(Get_U32_gPackHisDisChgCap());
  }

  /* End of Chart: '<S62>/Integration' */

  /* Update for Delay: '<S59>/Delay' */
  SOC_DW.Delay_DSTATE_j = get_Vxx_PackChgIntgCap();

  /* Update for Delay: '<S60>/Delay' */
  SOC_DW.Delay_DSTATE_ja = get_Vxx_PackDisChgIntgCap();
  Set_Vsx_gHisCapCalcStartFlag(0U);

  /* End of Outputs for RootInportFunctionCallGenerator generated from: '<Root>/Fcn_HisCapCalcTask_100ms_1' */
}

/* Model step function */
void Fcn_SOCInitTask_WkUp(void)
{
  int32_T rtb_DataTypeConversion1_e;
  int32_T rtb_S32_CapwithT_f;
  int16_T S16_BSOC_1e4;
  int16_T S16_PackSOC;
  int16_T bsoc_max_s16;

  /* RootInportFunctionCallGenerator generated from: '<Root>/Fcn_SOCInitTask_WkUp' incorporates:
   *  SubSystem: '<Root>/SOCInitCalc_WkUp1'
   */
  /* Chart: '<S9>/Schedule' incorporates:
   *  SubSystem: '<S9>/SOCInitCalc'
   */
  /* Chart: '<S90>/BSOCInit_wkup' incorporates:
   *  Inport: '<Root>/Vsx_rcvSCU_fail'
   *  Inport: '<Root>/Vxx_cell_v_max'
   *  Inport: '<Root>/Vxx_cell_v_min'
   *  Inport: '<Root>/Vxx_temp_min'
   */
  /*  从控或AFE单体电压、温度数据接收成功  */
  if (Get_Vsx_rcvSCU_fail() == constantPara.DEF_NO_ACTIVE) {
    /* Outputs for Function Call SubSystem: '<S95>/Fcn_OCVGetBSOC' */
    bsoc_max_s16 = SOC_Fcn_OCVGetBSOC(Get_Vxx_cell_v_max());
    S16_BSOC_1e4 = SOC_Fcn_OCVGetBSOC(Get_Vxx_cell_v_min());

    /* End of Outputs for SubSystem: '<S95>/Fcn_OCVGetBSOC' */

    /* Outputs for Function Call SubSystem: '<S95>/Fcn_HLBSOCCalcPackBSOC' */
    SOC_Fcn_HLBSOCCalcPackBSOC(bsoc_max_s16, S16_BSOC_1e4, &S16_PackSOC);

    /* End of Outputs for SubSystem: '<S95>/Fcn_HLBSOCCalcPackBSOC' */

    /* SignalConversion generated from: '<S95>/ SFunction ' incorporates:
     *  Inport: '<Root>/Vxx_cell_v_max'
     *  Inport: '<Root>/Vxx_cell_v_min'
     */
    Set_Vxx_pack_bsoc_wkup(S16_PackSOC);

    /* Outputs for Function Call SubSystem: '<S95>/Fcn_BSOCCalcTsoc' */
    /* Outputs for Atomic SubSystem: '<S100>/DisChgCapacity02CT25_LUT' */
    rtb_DataTypeConversion1_e = SOC_DisChgCapacity02CT25_LUT();

    /* End of Outputs for SubSystem: '<S100>/DisChgCapacity02CT25_LUT' */

    /* Outputs for Atomic SubSystem: '<S100>/DisChgCapacity02C_LUT' */
    rtb_S32_CapwithT_f = SOC_DisChgCapacity02C_LUT(Get_Vxx_temp_min());

    /* End of Outputs for SubSystem: '<S100>/DisChgCapacity02C_LUT' */

    /* Product: '<S101>/Divide' incorporates:
     *  Constant: '<S101>/Constant1'
     *  Constant: '<S101>/Constant2'
     *  Constant: '<S101>/Constant3'
     *  Constant: '<S101>/Constant4'
     *  Constant: '<S101>/Constant5'
     *  Gain: '<S101>/to1e4'
     *  Inport: '<Root>/Vxx_temp_min'
     *  Product: '<S101>/Divide1'
     *  Product: '<S101>/Divide2'
     *  Product: '<S101>/Product1'
     *  Product: '<S101>/Product2'
     *  Sum: '<S101>/Add'
     *  Sum: '<S101>/Add1'
     *  Sum: '<S101>/Sum1'
     *  Sum: '<S101>/Sum2'
     */
    rtb_DataTypeConversion1_e = div_s32_round((rtb_S32_CapwithT_f -
      div_nzp_s32_round((10000 - S16_PackSOC) * rtb_DataTypeConversion1_e, 10000))
      * 10000, rtb_S32_CapwithT_f - div_nzp_s32_round((10000 -
      constantPara.DEF_U16_DOD) * rtb_DataTypeConversion1_e, 10000));

    /* Saturate: '<S101>/Sat_N01to1' */
    if (rtb_DataTypeConversion1_e > 10000) {
      rtb_DataTypeConversion1_e = 10000;
    } else if (rtb_DataTypeConversion1_e < -10000) {
      rtb_DataTypeConversion1_e = -10000;
    }

    /* Outputs for Function Call SubSystem: '<S95>/Fcn_TSOCSaturation' */
    /* Saturate: '<S99>/Saturation' incorporates:
     *  Constant: '<S101>/Constant6'
     *  Constant: '<S101>/Constant7'
     *  DataTypeConversion: '<S101>/Data Type Conversion'
     *  Product: '<S101>/Divide3'
     *  Product: '<S101>/Product3'
     *  Saturate: '<S101>/Sat_N01to1'
     */
    rtb_DataTypeConversion1_e = (int16_T)div_nzp_s32_round
      (rtb_DataTypeConversion1_e * constantPara.DEF_U16_DOD, 10000);

    /* End of Outputs for SubSystem: '<S95>/Fcn_BSOCCalcTsoc' */
    if (rtb_DataTypeConversion1_e > 10000) {
      /* SignalConversion generated from: '<S95>/ SFunction ' */
      Set_Vxx_tsoc_disp_wkup(10000U);
    } else if (rtb_DataTypeConversion1_e < 0) {
      /* SignalConversion generated from: '<S95>/ SFunction ' */
      Set_Vxx_tsoc_disp_wkup(0U);
    } else {
      /* SignalConversion generated from: '<S95>/ SFunction ' */
      Set_Vxx_tsoc_disp_wkup((uint16_T)rtb_DataTypeConversion1_e);
    }

    /* End of Saturate: '<S99>/Saturation' */
    /* End of Outputs for SubSystem: '<S95>/Fcn_TSOCSaturation' */
  } else {
    /* SignalConversion generated from: '<S95>/ SFunction ' */
    Set_Vxx_pack_bsoc_wkup(5000);

    /* SignalConversion generated from: '<S95>/ SFunction ' */
    Set_Vxx_tsoc_disp_wkup(5000U);

    /*  使用50% SOC作为初始值输出 */
  }

  /* End of Chart: '<S90>/BSOCInit_wkup' */

  /* Chart: '<S9>/Schedule' incorporates:
   *  SubSystem: '<S9>/GetNVMInitValue'
   */
  /* Chart: '<S89>/HisSumCapInit' incorporates:
   *  Inport: '<Root>/Mxx_HisChgSumCap'
   *  Inport: '<Root>/Mxx_HisDisChgSumCap'
   *  Inport: '<Root>/Vsx_NVMHisSumCapBusChk_fail'
   */
  if (Get_Vsx_NVMHisSumCapBusChk_fail() == constantPara.DEF_ACTIVE) {
    SOC_B.Vxx_HisChgSumCap_wkup = 0U;
    SOC_B.Vxx_HisDisChgSumCap_wkup = 0U;
  } else {
    SOC_B.Vxx_HisChgSumCap_wkup = Get_Mxx_HisChgSumCap();
    SOC_B.Vxx_HisDisChgSumCap_wkup = Get_Mxx_HisDisChgSumCap();
  }

  /* End of Chart: '<S89>/HisSumCapInit' */

  /* Chart: '<S89>/HisCycNumInit1' incorporates:
   *  Inport: '<Root>/Mxx_CycNum_FCC'
   *  Inport: '<Root>/Mxx_HisSumCycNum'
   *  Inport: '<Root>/Mxx_delta_tsoc_Cyc'
   *  Inport: '<Root>/Vsx_NVMCycNumBusChk_fail'
   */
  if (Get_Vsx_NVMCycNumBusChk_fail() == constantPara.DEF_ACTIVE) {
    SOC_B.Vxx_HisSumCycNum_wkup = 0U;
    SOC_B.Vxx_delta_tsoc_disp_wkup = 0U;
    SOC_B.Vxx_CycNum_FCC_wkup = 0U;
  } else {
    SOC_B.Vxx_HisSumCycNum_wkup = Get_Mxx_HisSumCycNum();
    SOC_B.Vxx_delta_tsoc_disp_wkup = Get_Mxx_delta_tsoc_Cyc();
    SOC_B.Vxx_CycNum_FCC_wkup = Get_Mxx_CycNum_FCC();
  }

  /* End of Chart: '<S89>/HisCycNumInit1' */

  /* Chart: '<S89>/SOHInit' incorporates:
   *  Inport: '<Root>/Mxx_soh_FCC'
   *  Inport: '<Root>/Mxx_soh_FCC_Coefficient'
   *  Inport: '<Root>/Vsx_NVMSohBusChk_fail'
   */
  if (Get_Vsx_NVMSohBusChk_fail() == constantPara.DEF_ACTIVE) {
    SOC_B.Vxx_soh_FCC_wkup = 1000U;
    SOC_B.Vxx_soh_FCC_Coefficient_wkup = 0U;
  } else {
    SOC_B.Vxx_soh_FCC_wkup = Get_Mxx_soh_FCC();
    SOC_B.Vxx_soh_FCC_Coefficient_wkup = Get_Mxx_soh_FCC_Coefficient();
  }

  /* End of Chart: '<S89>/SOHInit' */
  Set_Vsx_gSOCInitCalcStartFlag(0U);

  /* End of Outputs for RootInportFunctionCallGenerator generated from: '<Root>/Fcn_SOCInitTask_WkUp' */
}

/* Model step function */
void Fcn_SOHCalcTask_1s_4(void)
{
  int32_T tmp;
  int32_T u0;
  uint32_T rtb_Product;
  uint16_T rtb_Add;
  uint8_T rtb_Vsx_FCC_vld;

  /* RootInportFunctionCallGenerator generated from: '<Root>/Fcn_SOHCalcTask_1s_4' incorporates:
   *  SubSystem: '<Root>/SOHCalc_1s'
   */
  /* Chart: '<S10>/Schedule' incorporates:
   *  SubSystem: '<S10>/SOHCalc'
   */
  /* Product: '<S110>/Product' incorporates:
   *  Constant: '<S110>/Constant'
   *  Constant: '<S110>/DisChgCapacity_02CT25'
   */
  rtb_Product = constantPara.Fcap_40D_Cap * constantPara.DEF_CELL_NUM_PARALLEL;

  /* Chart: '<S107>/SOH_FCC_Calc' */
  if (SOC_DW.temporalCounter_i1 < 31) {
    SOC_DW.temporalCounter_i1++;
  }

  if (SOC_DW.is_active_c24_SOC == 0) {
    SOC_DW.is_active_c24_SOC = 1U;
    SOC_DW.is_c24_SOC = SOC_IN_Init;
    Set_U16_gSOH_FCC(SOC_B.Vxx_soh_FCC_wkup);
    SOC_B.Sxx_soh_FCC = Get_U16_gSOH_FCC();
    rtb_Vsx_FCC_vld = constantPara.DEF_NO_ACTIVE;
  } else {
    switch (SOC_DW.is_c24_SOC) {
     case SOC_IN_CalcSOH_FCC:
      if ((SOC_DW.soh_FCC_u32 <= 1300U) && (SOC_DW.soh_FCC_u32 >= 300U)) {
        SOC_DW.temporalCounter_i1 = 0U;
        SOC_DW.is_c24_SOC = SOC_IN_UpdateFCC;
        Set_U16_gSOH_FCC((uint16_T)SOC_DW.soh_FCC_u32);
        SOC_B.Sxx_soh_FCC = Get_U16_gSOH_FCC();
        rtb_Vsx_FCC_vld = constantPara.DEF_ACTIVE;
      } else {
        SOC_DW.is_c24_SOC = SOC_IN_WaitFCCUpdate;
        rtb_Vsx_FCC_vld = constantPara.DEF_NO_ACTIVE;
      }
      break;

     case SOC_IN_Init:
      SOC_DW.is_c24_SOC = SOC_IN_WaitFCCUpdate;
      rtb_Vsx_FCC_vld = constantPara.DEF_NO_ACTIVE;
      break;

     case SOC_IN_UpdateFCC:
      rtb_Vsx_FCC_vld = constantPara.DEF_ACTIVE;
      if (SOC_DW.temporalCounter_i1 >= 20) {
        SOC_DW.is_c24_SOC = SOC_IN_WaitFCCUpdate;
        rtb_Vsx_FCC_vld = constantPara.DEF_NO_ACTIVE;
      }
      break;

     default:
      /* case IN_WaitFCCUpdate: */
      rtb_Vsx_FCC_vld = constantPara.DEF_NO_ACTIVE;
      if (SOC_B.Vsx_Fcc_update_flag == constantPara.DEF_ACTIVE) {
        SOC_DW.is_c24_SOC = SOC_IN_CalcSOH_FCC;
        if (rtb_Product == 0U) {
          SOC_DW.soh_FCC_u32 = MAX_uint32_T;

          /* Divide by zero handler */
        } else {
          SOC_DW.soh_FCC_u32 = mul_u32_sat(get_Vsx_Fcc_update_flag(), 1000U) /
            rtb_Product;
        }
      } else {
        SOC_B.Sxx_soh_FCC = Get_U16_gSOH_FCC();
      }
      break;
    }
  }

  /* End of Chart: '<S107>/SOH_FCC_Calc' */

  /* Chart: '<S111>/CycNum_FccLast' */
  if (SOC_DW.is_active_c16_SOC == 0) {
    SOC_DW.is_active_c16_SOC = 1U;
    SOC_DW.is_c16_SOC = SOC_IN_Init;
    SOC_B.Sxx_CycNum_FCC = SOC_B.Vxx_CycNum_FCC_wkup;
  } else if (SOC_DW.is_c16_SOC == SOC_IN_CycNum_FccLast) {
    if ((rtb_Vsx_FCC_vld == constantPara.DEF_ACTIVE) || (SOC_B.Sxx_CycNum_FCC >
         get_Sxx_HisSumCycNum())) {
      SOC_B.Sxx_CycNum_FCC = get_Sxx_HisSumCycNum();
    } else {
      /*  如果变量Sxx_HisSumCycNum被标定 */
    }
  } else {
    /* case IN_Init: */
    SOC_DW.is_c16_SOC = SOC_IN_CycNum_FccLast;
    if ((rtb_Vsx_FCC_vld == constantPara.DEF_ACTIVE) || (SOC_B.Sxx_CycNum_FCC >
         get_Sxx_HisSumCycNum())) {
      SOC_B.Sxx_CycNum_FCC = get_Sxx_HisSumCycNum();
    } else {
      /*  如果变量Sxx_HisSumCycNum被标定 */
    }
  }

  /* End of Chart: '<S111>/CycNum_FccLast' */

  /* Lookup_n-D: '<S111>/tab_Cyc_SOH' incorporates:
   *  Sum: '<S111>/Add3'
   */
  rtb_Add = look1_iu32lu32n16tu16_binlcse(get_Sxx_HisSumCycNum() -
    SOC_B.Sxx_CycNum_FCC, Tab_Cyc_SOH.Fmdl_cirNum, Tab_Cyc_SOH.Fmdl_SOHAged, 9U);

  /* Saturate: '<S111>/Saturation' */
  if (rtb_Add > 700) {
    rtb_Add = 700U;
  }

  /* Sum: '<S111>/Add' incorporates:
   *  Saturate: '<S111>/Saturation'
   */
  rtb_Add = (uint16_T)(SOC_B.Sxx_soh_FCC - rtb_Add);

  /* Chart: '<S107>/SOHFCC_CoefficientCalc' */
  if (SOC_DW.is_active_c23_SOC == 0) {
    SOC_DW.is_active_c23_SOC = 1U;
    SOC_DW.is_c23_SOC = SOC_IN_Init;
    Set_U8_gSOH_FCC_Coefficient(SOC_B.Vxx_soh_FCC_Coefficient_wkup);
    SOC_B.Sxx_soh_FCC_Coefficient = Get_U8_gSOH_FCC_Coefficient();
    SOC_DW.SOH_Cyc_last_u16 = rtb_Add;
  } else if (SOC_DW.is_c23_SOC == SOC_IN_CalcSOH_FCC_coef) {
    if ((SOC_DW.SOH_Cyc_last_u16 > rtb_Add) && (SOC_B.Sxx_soh_FCC_Coefficient >
         0)) {
      Set_U8_gSOH_FCC_Coefficient((uint8_T)(SOC_B.Sxx_soh_FCC_Coefficient - 1));
    }

    SOC_DW.SOH_Cyc_last_u16 = rtb_Add;
    if (rtb_Vsx_FCC_vld == constantPara.DEF_ACTIVE) {
      Set_U8_gSOH_FCC_Coefficient(10U);
    }

    SOC_B.Sxx_soh_FCC_Coefficient = Get_U8_gSOH_FCC_Coefficient();
  } else {
    /* case IN_Init: */
    SOC_DW.is_c23_SOC = SOC_IN_CalcSOH_FCC_coef;
    if ((SOC_DW.SOH_Cyc_last_u16 > rtb_Add) && (SOC_B.Sxx_soh_FCC_Coefficient >
         0)) {
      Set_U8_gSOH_FCC_Coefficient((uint8_T)(SOC_B.Sxx_soh_FCC_Coefficient - 1));
    }

    SOC_DW.SOH_Cyc_last_u16 = rtb_Add;
    if (rtb_Vsx_FCC_vld == constantPara.DEF_ACTIVE) {
      Set_U8_gSOH_FCC_Coefficient(10U);
    }

    SOC_B.Sxx_soh_FCC_Coefficient = Get_U8_gSOH_FCC_Coefficient();
  }

  /* End of Chart: '<S107>/SOHFCC_CoefficientCalc' */

  /* Saturate: '<S114>/Saturation1' */
  if (SOC_B.Sxx_soh_FCC_Coefficient <= 10) {
    rtb_Vsx_FCC_vld = SOC_B.Sxx_soh_FCC_Coefficient;
  } else {
    rtb_Vsx_FCC_vld = 10U;
  }

  /* End of Saturate: '<S114>/Saturation1' */

  /* DataTypeConversion: '<S114>/Data Type Conversion' incorporates:
   *  Constant: '<S114>/Constant'
   *  Product: '<S114>/Product'
   *  Product: '<S114>/Product1'
   *  Sum: '<S114>/Add'
   *  Sum: '<S114>/Add1'
   */
  rtb_Add = (uint16_T)((uint32_T)(10 - rtb_Vsx_FCC_vld) * rtb_Add + (uint16_T)
                       ((uint32_T)SOC_B.Sxx_soh_FCC * rtb_Vsx_FCC_vld));
  Set_Vsx_gSOHCalcStartFlag(0U);

  /* Chart: '<S10>/Schedule' incorporates:
   *  SubSystem: '<S10>/SOHCalc'
   */
  /* SignalConversion generated from: '<S10>/SOHCalc' incorporates:
   *  Constant: '<S109>/Constant'
   *  Product: '<S109>/Divide'
   *  Product: '<S109>/Product'
   */
  Set_Vxx_FCC(div_nzp_u32_round(SOC_B.Sxx_soh_FCC * rtb_Product, 1000U));

  /* SignalConversion generated from: '<S10>/SOHCalc' */
  Set_Vxx_pack_soh(rtb_Add);

  /* Chart: '<S10>/Schedule' incorporates:
   *  SubSystem: '<S10>/SOHCalc'
   */
  /* Product: '<S115>/Divide4' incorporates:
   *  Constant: '<S115>/Constant1'
   *  Inport: '<Root>/Vxx_BOL_soh_FCC'
   *  Product: '<S115>/Divide1'
   */
  if (Get_Vxx_BOL_soh_FCC() == 0) {
    u0 = MAX_int32_T;

    /* Divide by zero handler */
  } else {
    u0 = 1000 * rtb_Add / Get_Vxx_BOL_soh_FCC();
  }

  /* MinMax: '<S115>/Max' */
  if (get_Sxx_HisSumCycNum() >= 20U) {
    rtb_Product = get_Sxx_HisSumCycNum();
  } else {
    rtb_Product = 20U;
  }

  /* End of MinMax: '<S115>/Max' */

  /* Product: '<S115>/Divide2' incorporates:
   *  Constant: '<S115>/Constant5'
   *  Constant: '<S115>/cyc_l'
   *  DataTypeConversion: '<S115>/Data Type Conversion1'
   *  MinMax: '<S115>/Min'
   *  Product: '<S115>/Divide3'
   *  Sum: '<S115>/Add5'
   */
  if (SOC_ConstB.Add6 == 0) {
    tmp = MAX_int32_T;

    /* Divide by zero handler */
  } else {
    if (rtb_Product > 80U) {
      /* MinMax: '<S115>/Min' */
      rtb_Product = 80U;
    }

    tmp = (int32_T)(rtb_Product - 20U) * 500 / SOC_ConstB.Add6;
  }

  /* Sum: '<S115>/Add4' incorporates:
   *  Constant: '<S115>/Constant5'
   *  DataTypeConversion: '<S115>/Data Type Conversion'
   *  Product: '<S115>/Divide2'
   *  Product: '<S115>/Divide4'
   */
  u0 = (u0 - (int16_T)tmp) + 500;

  /* Saturate: '<S108>/Saturation2' */
  if (u0 > 10000) {
    /* SignalConversion generated from: '<S10>/SOHCalc' */
    Set_Vxx_pack_soh_disp(10000U);
  } else if (u0 < 3000) {
    /* SignalConversion generated from: '<S10>/SOHCalc' */
    Set_Vxx_pack_soh_disp(3000U);
  } else {
    /* SignalConversion generated from: '<S10>/SOHCalc' */
    Set_Vxx_pack_soh_disp((uint16_T)u0);
  }

  /* End of Saturate: '<S108>/Saturation2' */

  /* SignalConversion generated from: '<S10>/SOHCalc' */
  Set_Sxx_soh_FCC(SOC_B.Sxx_soh_FCC);

  /* SignalConversion generated from: '<S10>/SOHCalc' */
  Set_Sxx_soh_FCC_Coefficient(SOC_B.Sxx_soh_FCC_Coefficient);

  /* SignalConversion generated from: '<S10>/SOHCalc' */
  Set_Sxx_CycNum_FCC(SOC_B.Sxx_CycNum_FCC);

  /* End of Outputs for RootInportFunctionCallGenerator generated from: '<Root>/Fcn_SOHCalcTask_1s_4' */
}

/* Model step function */
void Fcn_TSOCCalcTask_100ms_3(void)
{
  int32_T rtb_DataTypeConversion1;
  int32_T rtb_S32_CapwithT;

  /* RootInportFunctionCallGenerator generated from: '<Root>/Fcn_TSOCCalcTask_100ms_3' incorporates:
   *  SubSystem: '<Root>/TSOCCalc_100ms'
   */
  /* Chart: '<S11>/Schedule' incorporates:
   *  SubSystem: '<S11>/BSOCCalcTSOC'
   */
  /* Outputs for Atomic SubSystem: '<S119>/DisChgCapacity02CT25_LUT' */
  rtb_DataTypeConversion1 = SOC_DisChgCapacity02CT25_LUT();

  /* End of Outputs for SubSystem: '<S119>/DisChgCapacity02CT25_LUT' */

  /* Outputs for Atomic SubSystem: '<S119>/DisChgCapacity02C_LUT' */
  /* Inport: '<Root>/Vxx_temp_min' */
  rtb_S32_CapwithT = SOC_DisChgCapacity02C_LUT(Get_Vxx_temp_min());

  /* End of Outputs for SubSystem: '<S119>/DisChgCapacity02C_LUT' */
  Set_Vsx_gTSOCCalcStartFlag(0U);

  /* Chart: '<S11>/Schedule' incorporates:
   *  SubSystem: '<S11>/BSOCCalcTSOC'
   */
  /* Product: '<S122>/Divide' incorporates:
   *  Constant: '<S122>/Constant1'
   *  Constant: '<S122>/Constant2'
   *  Constant: '<S122>/Constant3'
   *  Constant: '<S122>/Constant4'
   *  Constant: '<S122>/Constant5'
   *  Gain: '<S122>/to1e4'
   *  Product: '<S122>/Divide1'
   *  Product: '<S122>/Divide2'
   *  Product: '<S122>/Product1'
   *  Product: '<S122>/Product2'
   *  Sum: '<S122>/Add'
   *  Sum: '<S122>/Add1'
   *  Sum: '<S122>/Sum1'
   *  Sum: '<S122>/Sum2'
   */
  rtb_DataTypeConversion1 = div_s32_round((rtb_S32_CapwithT - div_nzp_s32_round
    ((10000 - get_Sxx_pack_bsoc()) * rtb_DataTypeConversion1, 10000)) * 10000,
    rtb_S32_CapwithT - div_nzp_s32_round((10000 - constantPara.DEF_U16_DOD) *
    rtb_DataTypeConversion1, 10000));

  /* Saturate: '<S122>/Sat_N01to1' */
  if (rtb_DataTypeConversion1 > 10000) {
    rtb_DataTypeConversion1 = 10000;
  } else if (rtb_DataTypeConversion1 < -10000) {
    rtb_DataTypeConversion1 = -10000;
  }

  /* SignalConversion generated from: '<S11>/BSOCCalcTSOC' incorporates:
   *  Constant: '<S122>/Constant6'
   *  Constant: '<S122>/Constant7'
   *  DataTypeConversion: '<S122>/Data Type Conversion'
   *  Product: '<S122>/Divide3'
   *  Product: '<S122>/Product3'
   *  Saturate: '<S122>/Sat_N01to1'
   */
  Set_Vxx_pack_tsoc((int16_T)div_nzp_s32_round(rtb_DataTypeConversion1 *
    constantPara.DEF_U16_DOD, 10000));

  /* End of Outputs for RootInportFunctionCallGenerator generated from: '<Root>/Fcn_TSOCCalcTask_100ms_3' */
}

/* Model step function */
void Fcn_TSOCDispCalcTask_100ms_4(void)
{
  int32_T rtb_Add;
  int32_T tmp;
  int16_T Switch;
  boolean_T guard1;

  /* RootInportFunctionCallGenerator generated from: '<Root>/Fcn_TSOCDispCalcTask_100ms_4' incorporates:
   *  SubSystem: '<Root>/TSOCDispCalc_100ms'
   */
  /* Chart: '<S12>/Schedule' incorporates:
   *  SubSystem: '<S12>/TSOCDispCalc'
   */
  /* Delay: '<S127>/Delay' */
  if (SOC_DW.icLoad) {
    SOC_DW.Delay_DSTATE = get_Vxx_IntgBSOC();
  }

  /* Sum: '<S127>/Add' incorporates:
   *  Delay: '<S127>/Delay'
   */
  rtb_Add = get_Vxx_IntgBSOC() - SOC_DW.Delay_DSTATE;

  /* Abs: '<S127>/Abs' */
  if (rtb_Add < 0) {
    tmp = -rtb_Add;
  } else {
    tmp = rtb_Add;
  }

  /* Switch: '<S127>/Switch' incorporates:
   *  Abs: '<S127>/Abs'
   *  Constant: '<S129>/Constant'
   *  RelationalOperator: '<S129>/Compare'
   */
  if (tmp >= 50) {
    /* Switch: '<S127>/Switch' incorporates:
     *  Constant: '<S127>/Constant'
     */
    Switch = 0;
  } else {
    /* Switch: '<S127>/Switch' incorporates:
     *  DataTypeConversion: '<S127>/Data Type Conversion'
     */
    Switch = (int16_T)rtb_Add;
  }

  /* End of Switch: '<S127>/Switch' */

  /* Chart: '<S126>/TSOCDispCalc' incorporates:
   *  Inport: '<Root>/Vsx_FullChargeFlag'
   *  Inport: '<Root>/Vsx_FullDischargeFlag'
   */
  if (SOC_DW.is_active_c22_SOC == 0) {
    SOC_DW.is_active_c22_SOC = 1U;
    SOC_DW.is_c22_SOC = SOC_IN_Init_i;
    Set_U16_gPackTSOCDisp(get_Vxx_tsoc_disp_wkup());
    SOC_B.Sxx_tsoc_disp = Get_U16_gPackTSOCDisp();
  } else {
    guard1 = false;
    switch (SOC_DW.is_c22_SOC) {
     case SOC_IN_DisplayFollow:
      if (Get_Vsx_FullDischargeFlag() == constantPara.DEF_ACTIVE) {
        SOC_DW.is_c22_SOC = SOC_IN_EndDischargeCorrection;
        Set_U16_gPackTSOCDisp(0U);
        SOC_B.Sxx_tsoc_disp = 0U;
      } else if (get_Vsx_BSOCCorrectionFlag() == constantPara.DEF_ACTIVE) {
        if (((SOC_B.Vxx_Corrected_tsoc + 500 >= Get_U16_gPackTSOCDisp()) &&
             (SOC_B.Vxx_Corrected_tsoc < Get_U16_gPackTSOCDisp())) ||
            ((SOC_B.Vxx_Corrected_tsoc <= Get_U16_gPackTSOCDisp() + 1000) &&
             (Get_U16_gPackTSOCDisp() < SOC_B.Vxx_Corrected_tsoc))) {
          tmp = SOC_DW.correctTimeCnt + 1;
          if (SOC_DW.correctTimeCnt + 1 > 255) {
            tmp = 255;
          }

          SOC_DW.correctTimeCnt = (uint8_T)tmp;
          if (SOC_DW.correctTimeCnt >= 120) {
            guard1 = true;
          } else {
            SOC_DW.is_c22_SOC = SOC_IN_waitOut;
          }
        } else {
          guard1 = true;
        }
      } else if (Get_Vsx_FullChargeFlag() == constantPara.DEF_ACTIVE) {
        SOC_DW.is_c22_SOC = SOC_IN_EndChargeCorrection;
        Set_U16_gPackTSOCDisp(10000U);
        SOC_B.Sxx_tsoc_disp = 10000U;
      } else {
        /* Outputs for Function Call SubSystem: '<S128>/Fcn_TSOC_dispfollow' */
        SOC_B.Sxx_tsoc_disp = SOC_Fcn_TSOC_dispfollow(Get_U16_gPackTSOCDisp(),
          get_Vxx_pack_tsoc(), Switch, get_Vxx_cell_current(), SOC_B.Switch_b,
          &SOC_DW.Fcn_TSOC_dispfollow);

        /* End of Outputs for SubSystem: '<S128>/Fcn_TSOC_dispfollow' */
        Set_U16_gPackTSOCDisp(SOC_B.Sxx_tsoc_disp);
        SOC_clearCorrectCnt();
      }
      break;

     case SOC_IN_EndChargeCorrection:
      if (Get_Vsx_FullChargeFlag() == constantPara.DEF_NO_ACTIVE) {
        SOC_DW.is_c22_SOC = SOC_IN_DisplayFollow;

        /* Outputs for Function Call SubSystem: '<S128>/Fcn_TSOC_dispfollow' */
        SOC_B.Sxx_tsoc_disp = SOC_Fcn_TSOC_dispfollow(Get_U16_gPackTSOCDisp(),
          get_Vxx_pack_tsoc(), Switch, get_Vxx_cell_current(), SOC_B.Switch_b,
          &SOC_DW.Fcn_TSOC_dispfollow);

        /* End of Outputs for SubSystem: '<S128>/Fcn_TSOC_dispfollow' */
        Set_U16_gPackTSOCDisp(SOC_B.Sxx_tsoc_disp);
        SOC_clearCorrectCnt();
      }
      break;

     case SOC_IN_EndDischargeCorrection:
      if (Get_Vsx_FullDischargeFlag() == constantPara.DEF_NO_ACTIVE) {
        SOC_DW.is_c22_SOC = SOC_IN_DisplayFollow;

        /* Outputs for Function Call SubSystem: '<S128>/Fcn_TSOC_dispfollow' */
        SOC_B.Sxx_tsoc_disp = SOC_Fcn_TSOC_dispfollow(Get_U16_gPackTSOCDisp(),
          get_Vxx_pack_tsoc(), Switch, get_Vxx_cell_current(), SOC_B.Switch_b,
          &SOC_DW.Fcn_TSOC_dispfollow);

        /* End of Outputs for SubSystem: '<S128>/Fcn_TSOC_dispfollow' */
        Set_U16_gPackTSOCDisp(SOC_B.Sxx_tsoc_disp);
        SOC_clearCorrectCnt();
      }
      break;

     case SOC_IN_Init_i:
      SOC_DW.is_c22_SOC = SOC_IN_DisplayFollow;

      /* Outputs for Function Call SubSystem: '<S128>/Fcn_TSOC_dispfollow' */
      SOC_B.Sxx_tsoc_disp = SOC_Fcn_TSOC_dispfollow(Get_U16_gPackTSOCDisp(),
        get_Vxx_pack_tsoc(), Switch, get_Vxx_cell_current(), SOC_B.Switch_b,
        &SOC_DW.Fcn_TSOC_dispfollow);

      /* End of Outputs for SubSystem: '<S128>/Fcn_TSOC_dispfollow' */
      Set_U16_gPackTSOCDisp(SOC_B.Sxx_tsoc_disp);
      SOC_clearCorrectCnt();
      break;

     case SOC_IN_SmallCurrentCorrection_h:
      if (get_Vsx_BSOCCorrectionFlag() == constantPara.DEF_NO_ACTIVE) {
        SOC_DW.is_c22_SOC = SOC_IN_DisplayFollow;

        /* Outputs for Function Call SubSystem: '<S128>/Fcn_TSOC_dispfollow' */
        SOC_B.Sxx_tsoc_disp = SOC_Fcn_TSOC_dispfollow(Get_U16_gPackTSOCDisp(),
          get_Vxx_pack_tsoc(), Switch, get_Vxx_cell_current(), SOC_B.Switch_b,
          &SOC_DW.Fcn_TSOC_dispfollow);

        /* End of Outputs for SubSystem: '<S128>/Fcn_TSOC_dispfollow' */
        Set_U16_gPackTSOCDisp(SOC_B.Sxx_tsoc_disp);
        SOC_clearCorrectCnt();
      }
      break;

     default:
      /* case IN_waitOut: */
      if (get_Vsx_BSOCCorrectionFlag() == constantPara.DEF_NO_ACTIVE) {
        SOC_DW.is_c22_SOC = SOC_IN_DisplayFollow;

        /* Outputs for Function Call SubSystem: '<S128>/Fcn_TSOC_dispfollow' */
        SOC_B.Sxx_tsoc_disp = SOC_Fcn_TSOC_dispfollow(Get_U16_gPackTSOCDisp(),
          get_Vxx_pack_tsoc(), Switch, get_Vxx_cell_current(), SOC_B.Switch_b,
          &SOC_DW.Fcn_TSOC_dispfollow);

        /* End of Outputs for SubSystem: '<S128>/Fcn_TSOC_dispfollow' */
        Set_U16_gPackTSOCDisp(SOC_B.Sxx_tsoc_disp);
        SOC_clearCorrectCnt();
      }
      break;
    }

    if (guard1) {
      SOC_DW.is_c22_SOC = SOC_IN_SmallCurrentCorrection_h;
      SOC_DW.correctTimeCnt = 0U;
      Set_U16_gPackTSOCDisp(SOC_B.Vxx_Corrected_tsoc);
      SOC_B.Sxx_tsoc_disp = Get_U16_gPackTSOCDisp();
    }
  }

  /* End of Chart: '<S126>/TSOCDispCalc' */

  /* Update for Delay: '<S127>/Delay' */
  SOC_DW.icLoad = false;
  SOC_DW.Delay_DSTATE = get_Vxx_IntgBSOC();
  Set_Vsx_gTSOCDispCalcStartFlag(0U);

  /* SignalConversion generated from: '<S12>/TSOCDispCalc' */
  Set_Sxx_tsoc_disp(SOC_B.Sxx_tsoc_disp);

  /* End of Outputs for RootInportFunctionCallGenerator generated from: '<Root>/Fcn_TSOCDispCalcTask_100ms_4' */
}

/* Model initialize function */
void SOC_initialize(void)
{
  /* Registration code */

  /* initialize error status */
  rtmSetErrorStatus(SOC_M, (NULL));

  /* block I/O */
  (void) memset(((void *) &SOC_B), 0,
                sizeof(B_SOC_T));

  /* states (dwork) */
  (void) memset((void *)&SOC_DW, 0,
                sizeof(DW_SOC_T));

  {
    int16_T S16_PackSOC;

    /* SystemInitialize for RootInportFunctionCallGenerator generated from: '<Root>/Fcn_SOCInitTask_WkUp' incorporates:
     *  SubSystem: '<Root>/SOCInitCalc_WkUp1'
     */
    /* SystemInitialize for Chart: '<S9>/Schedule' incorporates:
     *  SubSystem: '<S9>/SOCInitCalc'
     */
    /* SystemInitialize for Chart: '<S90>/BSOCInit_wkup' incorporates:
     *  SubSystem: '<S95>/Fcn_HLBSOCCalcPackBSOC'
     */
    SOC_Fcn_HLBSOCCalcPackBSOC_Init(&S16_PackSOC);

    /* SystemInitialize for Chart: '<S9>/Schedule' incorporates:
     *  SubSystem: '<S9>/GetNVMInitValue'
     */
    /* SystemInitialize for Chart: '<S89>/HisSumCapInit' */
    SOC_B.Vxx_HisChgSumCap_wkup = 0U;
    SOC_B.Vxx_HisDisChgSumCap_wkup = 0U;

    /* SystemInitialize for Chart: '<S89>/HisCycNumInit1' */
    SOC_B.Vxx_HisSumCycNum_wkup = 0U;
    SOC_B.Vxx_delta_tsoc_disp_wkup = 0U;
    SOC_B.Vxx_CycNum_FCC_wkup = 0U;

    /* SystemInitialize for Chart: '<S89>/SOHInit' */
    SOC_B.Vxx_soh_FCC_Coefficient_wkup = 0U;
    SOC_B.Vxx_soh_FCC_wkup = 0U;

    /* End of SystemInitialize for RootInportFunctionCallGenerator generated from: '<Root>/Fcn_SOCInitTask_WkUp' */

    /* SystemInitialize for RootInportFunctionCallGenerator generated from: '<Root>/Fcn_HisCapCalcTask_100ms_1' incorporates:
     *  SubSystem: '<Root>/HistoryCapacityCalc_100ms'
     */
    /* SystemInitialize for Chart: '<S6>/Schedule' incorporates:
     *  SubSystem: '<S6>/HisSumCapCalc'
     */
    /* SystemInitialize for Chart: '<S61>/Integration' */
    SOC_DW.is_active_c1_SOC = 0U;
    SOC_DW.is_c1_SOC = SOC_IN_NO_ACTIVE_CHILD;

    /* SystemInitialize for Chart: '<S62>/Integration' */
    SOC_DW.is_active_c3_SOC = 0U;
    SOC_DW.is_c3_SOC = SOC_IN_NO_ACTIVE_CHILD;

    /* End of SystemInitialize for RootInportFunctionCallGenerator generated from: '<Root>/Fcn_HisCapCalcTask_100ms_1' */

    /* SystemInitialize for RootInportFunctionCallGenerator generated from: '<Root>/Fcn_BSOCCalcTask_100ms_2' incorporates:
     *  SubSystem: '<Root>/BSOCCalc_100ms'
     */
    /* SystemInitialize for Chart: '<S1>/Schedule' incorporates:
     *  SubSystem: '<S1>/BSOCCalc'
     */
    /* InitializeConditions for Delay: '<S16>/Delay' */
    SOC_DW.icLoad_e = true;
    SOC_DW.temporalCounter_i1_l = 0U;
    SOC_B.Vxx_pack_bsoc_1e5 = 0;
    SOC_DW.SmallCurrentCounter_u32 = 0U;
    SOC_B.Vsx_BSOCCorrectionFlag = 0U;
    SOC_B.Vxx_Corrected_tsoc = 0U;
    SOC_DW.is_active_c42_SOC = 0U;
    SOC_DW.is_c42_SOC = SOC_IN_NO_ACTIVE_CHILD;

    /* SystemInitialize for Chart: '<S15>/BSOCIntegrationCalc' incorporates:
     *  SubSystem: '<S17>/Fcn_HLBSOCCalcPackBSOC'
     */
    SOC_Fcn_HLBSOCCalcPackBSOC_Init(&S16_PackSOC);

    /* End of SystemInitialize for RootInportFunctionCallGenerator generated from: '<Root>/Fcn_BSOCCalcTask_100ms_2' */

    /* SystemInitialize for RootInportFunctionCallGenerator generated from: '<Root>/Fcn_TSOCDispCalcTask_100ms_4' incorporates:
     *  SubSystem: '<Root>/TSOCDispCalc_100ms'
     */
    /* SystemInitialize for Chart: '<S12>/Schedule' incorporates:
     *  SubSystem: '<S12>/TSOCDispCalc'
     */
    /* InitializeConditions for Delay: '<S127>/Delay' */
    SOC_DW.icLoad = true;

    /* SystemInitialize for Chart: '<S126>/TSOCDispCalc' */
    SOC_B.Sxx_tsoc_disp = 0U;
    SOC_DW.correctTimeCnt = 0U;
    SOC_DW.is_active_c22_SOC = 0U;
    SOC_DW.is_c22_SOC = SOC_IN_NO_ACTIVE_CHILD;

    /* End of SystemInitialize for RootInportFunctionCallGenerator generated from: '<Root>/Fcn_TSOCDispCalcTask_100ms_4' */

    /* SystemInitialize for RootInportFunctionCallGenerator generated from: '<Root>/Fcn_EDVCorrectionTask_100ms_5' incorporates:
     *  SubSystem: '<Root>/EDVCorrection_100ms'
     */
    /* SystemInitialize for Chart: '<S4>/Schedule' incorporates:
     *  SubSystem: '<S4>/EDVCorrection'
     */
    /* SystemInitialize for Chart: '<S41>/EDVCorrection' */
    SOC_DW.cnt_50s = 0U;
    SOC_DW.cv_now = 0U;
    SOC_DW.cvChgCnt = 0U;
    SOC_DW.OCVend = 0;
    SOC_DW.cnt_state = 0U;
    SOC_B.Vxx_CV_Est = 0U;
    SOC_DW.is_active_c18_SOC = 0U;
    SOC_DW.is_c18_SOC = SOC_IN_NO_ACTIVE_CHILD;

    /* End of SystemInitialize for RootInportFunctionCallGenerator generated from: '<Root>/Fcn_EDVCorrectionTask_100ms_5' */

    /* SystemInitialize for RootInportFunctionCallGenerator generated from: '<Root>/Fcn_CycNumCalcTask_100ms_1' incorporates:
     *  SubSystem: '<Root>/CycNumCalc_100ms1'
     */
    /* SystemInitialize for Chart: '<S2>/Schedule' incorporates:
     *  SubSystem: '<S2>/CycNumCalc'
     */
    /* InitializeConditions for Delay: '<S33>/Delay' */
    SOC_DW.icLoad_p = true;

    /* SystemInitialize for Chart: '<S31>/CycNumCalc' */
    SOC_B.Sxx_delta_tsoc_disp = 0U;
    SOC_DW.is_active_c7_SOC = 0U;
    SOC_DW.is_c7_SOC = SOC_IN_NO_ACTIVE_CHILD;

    /* End of SystemInitialize for RootInportFunctionCallGenerator generated from: '<Root>/Fcn_CycNumCalcTask_100ms_1' */

    /* SystemInitialize for RootInportFunctionCallGenerator generated from: '<Root>/Fcn_FCCCalcTask_1s_3' incorporates:
     *  SubSystem: '<Root>/FCCCalc_1s'
     */
    /* SystemInitialize for Chart: '<S5>/Schedule' incorporates:
     *  SubSystem: '<S5>/FCCCalc'
     */
    /* SystemInitialize for Chart: '<S49>/FCCCalc' */
    SOC_DW.temporalCounter_i1_m = 0U;
    SOC_B.Vsx_Fcc_update_flag = 0U;
    SOC_B.Vxx_Update_FCC = 0U;
    SOC_DW.FCC_PackHisChgCap_u32 = 0U;
    SOC_DW.FCC_PackHisDisChgCap_u32 = 0U;
    SOC_DW.WaitFcc_Cnt_u32 = 0U;
    SOC_DW.is_active_c33_SOC = 0U;
    SOC_DW.is_c33_SOC = SOC_IN_NO_ACTIVE_CHILD;

    /* End of SystemInitialize for RootInportFunctionCallGenerator generated from: '<Root>/Fcn_FCCCalcTask_1s_3' */

    /* SystemInitialize for RootInportFunctionCallGenerator generated from: '<Root>/Fcn_SOHCalcTask_1s_4' incorporates:
     *  SubSystem: '<Root>/SOHCalc_1s'
     */
    /* SystemInitialize for Chart: '<S10>/Schedule' incorporates:
     *  SubSystem: '<S10>/SOHCalc'
     */
    /* SystemInitialize for Chart: '<S111>/CycNum_FccLast' */
    SOC_B.Sxx_CycNum_FCC = 0U;
    SOC_DW.is_active_c16_SOC = 0U;
    SOC_DW.is_c16_SOC = SOC_IN_NO_ACTIVE_CHILD;

    /* SystemInitialize for Chart: '<S107>/SOHFCC_CoefficientCalc' */
    SOC_DW.SOH_Cyc_last_u16 = 0U;
    SOC_B.Sxx_soh_FCC_Coefficient = 0U;
    SOC_DW.is_active_c23_SOC = 0U;
    SOC_DW.is_c23_SOC = SOC_IN_NO_ACTIVE_CHILD;

    /* SystemInitialize for Chart: '<S107>/SOH_FCC_Calc' */
    SOC_DW.temporalCounter_i1 = 0U;
    SOC_B.Sxx_soh_FCC = 0U;
    SOC_DW.soh_FCC_u32 = 0U;
    SOC_DW.is_active_c24_SOC = 0U;
    SOC_DW.is_c24_SOC = SOC_IN_NO_ACTIVE_CHILD;

    /* End of SystemInitialize for RootInportFunctionCallGenerator generated from: '<Root>/Fcn_SOHCalcTask_1s_4' */

    /* SystemInitialize for RootInportFunctionCallGenerator generated from: '<Root>/Fcn_DataStoreNVMTask_1s_7' incorporates:
     *  SubSystem: '<Root>/DataStoreNVM_1s'
     */
    /* SystemInitialize for Chart: '<S3>/Schedule' incorporates:
     *  SubSystem: '<S3>/ResTimeCalc'
     */
    /* SystemInitialize for Chart: '<S35>/DataStoreNVM' */
    SOC_DW.TSOC_disp_Mark_u16 = 0U;
    SOC_DW.PackBSOC_Mark_s16 = 0;
    SOC_DW.is_active_c36_SOC = 0U;
    SOC_DW.is_c36_SOC = SOC_IN_NO_ACTIVE_CHILD;

    /* End of SystemInitialize for RootInportFunctionCallGenerator generated from: '<Root>/Fcn_DataStoreNVMTask_1s_7' */
  }
}

/*
 * File trailer for generated code.
 *
 * [EOF]
 */
