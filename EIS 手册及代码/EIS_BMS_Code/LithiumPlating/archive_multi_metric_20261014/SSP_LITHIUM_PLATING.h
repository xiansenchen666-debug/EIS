#ifndef SSP_LITHIUM_PLATING_H
#define SSP_LITHIUM_PLATING_H
/* Portable float32 EIS screening core; no HAL, allocation, or host dependency.
 * Input impedance is ohm. Output impedance features are milliohm.
 * A SUSPECT result denotes aging-inconsistent EIS, not confirmed metallic Li.
 */
#include <stdint.h>
#define LP_FEATURE_COUNT 11u
#define LP_MODEL_VERSION 0x0101u
#define LP_FIT_POINTS 25u
enum { LP_RARC, LP_SPAN1, LP_POL01, LP_PHASE1, LP_PHASE10, LP_PHASE100,
       LP_LF_SLOPE, LP_ARC_PEAK, LP_IM01, LP_R0, LP_SPAN10 };
enum { LP_EMPTY, LP_COLLECTING, LP_COMPUTING, LP_NO_DEVIATION, LP_SUSPECT,
       LP_CONDITIONS, LP_RANGE, LP_BAD_SPECTRUM, LP_ABORTED };
enum { LP_REASON_FAMILY=1u, LP_REASON_SOC=2u, LP_REASON_SOH=4u,
       LP_REASON_TEMP=8u, LP_REASON_REST=16u, LP_REASON_RANGE=32u,
       LP_REASON_SPECTRUM=64u, LP_REASON_FIT=128u, LP_REASON_INCOMPLETE=256u,
       LP_REASON_CHANGED=512u };
typedef struct { float hz, real, imag; } LP_Point;
typedef struct {
    float temperature, soc, soh;
    uint16_t invalid_reasons;
} LP_Context;
typedef struct {
    float value[LP_FEATURE_COUNT];
    float baseline[LP_FEATURE_COUNT];
    float score[LP_FEATURE_COUNT];
    float combined_score, fit_error_pct;
    uint16_t valid_mask, baseline_mask, trigger_mask, reasons;
    uint8_t status, point_count;
} LP_Result;
/* One shared workspace, not one per cell. LP_Step performs <= 2 candidates. */
typedef struct {
    float re[LP_FIT_POINTS], im[LP_FIT_POINTS];
    float best_error, best_r, best_logtau, best_alpha;
    float center_tau, center_alpha, step_tau, step_alpha;
    uint16_t candidate;
    uint8_t level, finished;
} LP_Work;
/* Initialize features + fit workspace. Accepts sorted or unsorted spectra;
 * rejects duplicate frequencies in the used band and gaps > 0.51 decades.
 * Only 0.04..3500 Hz is read; 0.04..0.1 supports interpolation at 0.1 Hz.
 * Features/fit use 0.1..1000 Hz; >3500 Hz artifacts do not invalidate it.
 */
void LP_Begin(const LP_Point *points, uint16_t count, LP_Result *out, LP_Work *work);
uint8_t LP_Step(LP_Result *out, LP_Work *work);
void LP_Classify(const LP_Context *context, LP_Result *out);
#endif
