#ifndef SSP_PLATING_Z1_H
#define SSP_PLATING_Z1_H
#include <stdint.h>
/* Absolute Re/Im envelopes at 1,10,100 Hz; four-frequency Flash layout retained. */
#define LP_MODEL_VERSION 0x0303u
#define LP_FEATURES 8u
#define LP_FREQUENCIES 4u /* Stored baseline stride. */
#define LP_ACTIVE_FREQUENCIES 3u
#define LP_HISTORY_REPEATS 4u
#define LP_REQUIRED_FREQUENCIES 2u
enum { LP_EMPTY,LP_COLLECTING,LP_COMPUTING,LP_NO_DEVIATION,LP_SUSPECT,
       LP_CONDITIONS,LP_RANGE,LP_BAD_SPECTRUM,LP_ABORTED,LP_REFERENCE,LP_SINGLE_FREQUENCY };
enum { LP_REASON_FAMILY=1u,LP_REASON_SOC=2u,LP_REASON_SOH=4u,
       LP_REASON_TEMP=8u,LP_REASON_REST=16u,LP_REASON_RANGE=32u,
       LP_REASON_SPECTRUM=64u,LP_REASON_MODEL=128u,LP_REASON_INCOMPLETE=256u,
       LP_REASON_CHANGED=512u,LP_REASON_REFERENCE=1024u,LP_REASON_REPEAT=2048u };
enum { LP_HAS_BASELINE=1u,LP_HAS_REFERENCE=2u,LP_CAPTURED_REFERENCE=4u,
       LP_DUPLICATE=8u,LP_PAIRED_COMPARISON=16u,LP_ABSOLUTE_COMPARISON=32u };
/* ADD_REFERENCE is a legacy replay batch selector, never a required reference.
 * All three modes classify absolute values. LIVE evaluates each scan alone. */
enum { LP_COMPARE=0u,LP_ADD_REFERENCE=1u,LP_LIVE=2u };
typedef struct { float hz,real,imag; } LP_Point; /* Input unit: Ohm. */
typedef struct { float temperature,soc,soh;uint16_t invalid_reasons; } LP_Context;
typedef struct {
    float value[LP_FEATURES],normal[LP_FEATURES],lower[LP_FEATURES],upper[LP_FEATURES];
    /* Legacy evidence slots retained for native-tool ABI; always zero in 0x0301. */
    float reference[LP_FEATURES],reference_normal[LP_FEATURES];
    float actual_delta[LP_FEATURES],expected_delta[LP_FEATURES],residual[LP_FEATURES];
    float tolerance[LP_FEATURES],deviation_pct[LP_FEATURES],threshold_pct[LP_FEATURES];
    float score; /* Number of abnormal selected frequencies, 0..3. */
    uint16_t reasons,flags,reference_count,current_count;
    uint8_t status,point_count,feature_mask,frequency_mask;
} LP_Result;
typedef struct { float noise[LP_FEATURES];uint16_t profile;uint8_t finished,reserved; } LP_Work;
/* Two independent replay repeat batches keyed by cell identity; RAM only.
 * The legacy reference_* bank supports old upload flags, not subtraction. */
typedef struct {
    float reference[LP_FEATURES],current[LP_FEATURES];
    float reference_soh,reference_temperature,reference_soc;
    float current_soh,current_temperature,current_soc;
    uint32_t reference_tokens[LP_HISTORY_REPEATS],current_tokens[LP_HISTORY_REPEATS];
    uint16_t reference_count,current_count;
} LP_History;
/* Median sorts the supplied, nonempty scratch buffer in place. */
float LP_Median(float *values, unsigned count);
uint8_t LP_ExtractFeatures(const LP_Point *points, uint16_t count, float *values);
void LP_Begin(const LP_Point *p,uint16_t count,const LP_Context *ctx,LP_Result *r,LP_Work *w);
uint8_t LP_Step(LP_Result *r,LP_Work *w);
void LP_Classify(const LP_Context *ctx,LP_History *history,LP_Result *r,const LP_Work *w,uint8_t mode,uint32_t token);
uint16_t LP_RawCount(void);
/* Flash feature access: four frequencies, Re/Im in mOhm. */
uint8_t LP_RawFeatureAt(uint16_t spectrum,uint8_t feature,double *value);
/* Legacy accessor returns Ohm, using the stored target-frequency feature. */
uint8_t LP_RawPointAt(uint16_t spectrum,uint8_t point,double *frequency,double *real);
uint8_t LP_GetBaseline(float temperature,float soc,float soh,float *center,float *low,float *high,float *noise);
#endif
