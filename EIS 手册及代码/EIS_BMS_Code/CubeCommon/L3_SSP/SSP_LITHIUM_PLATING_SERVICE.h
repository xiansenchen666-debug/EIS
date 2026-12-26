#ifndef SSP_LITHIUM_PLATING_SERVICE_H
#define SSP_LITHIUM_PLATING_SERVICE_H
#include "SSP_PLATING_Z1.h"
#include <stdbool.h>
#define LP_CHANNELS 13u
#define LP_REPLAY_POINTS 96u
#define LP_REPORT_PROTOCOL 4u
#define LP_PEER_MODEL_VERSION 0x0308u
#define LP_PEER_FREQ_REL_TOLERANCE 0.20f
#define LP_REASON_TARGET_MISSING 4096u
/* Pending means incomplete/invalid conditions. Degree counts 1..4 abnormal items (three frequencies plus Rct). */
#define LP_REPORT_PENDING 0u
#define LP_REPORT_CLEAR 1u
#define LP_REPORT_SUSPECT 2u
#pragma pack(push,1)
typedef struct {
    uint32_t cell_identity;
    uint8_t state;
    float degree; /* MCU grade: abnormal item count 1..4; otherwise zero. */
} LP_CudCell;
typedef struct {
    uint16_t protocol_version, model_version;
    uint32_t sequence;
    uint8_t cell_count, source_flags; /* bit0 replay, bit1 assumed context */
    LP_CudCell cells[LP_CHANNELS];
} LP_CudSummary;
/* Read-only 0xD0..0xDC. Legacy 88-byte prefix; live v5 is 124 bytes.
 * Six wire slots: Re1, Re10, Re100, Im1, Im10, Im100. Live v5 leaves Im slots zero.
 * Live votes require a real/Rct residual strictly below negative tolerance.
 * available/evaluated masks are distinct from abnormal frequency_mask. */
typedef struct {
    uint8_t version, channel, state, grade;
    uint32_t cell_identity, sequence;
    uint16_t reasons;
    uint8_t feature_mask, frequency_mask;
    float residual_mohm[6];
    float deviation_pct[6];
    float threshold_pct[6];
    uint32_t frequency_millihz[3];
    uint8_t available_mask, evaluated_mask, rct_state, reserved;
    /* Rct state: 0 missing pair, 1 reference unavailable, 2 no downward exceedance, 3 below reference beyond tolerance. */
    float rct_mohm, rct_reference_mohm, rct_delta_mohm;
    float rct_deviation_pct, rct_threshold_pct;
} LP_CudDetail;
/* 0xBE transaction: op 1 begin, 2 append, 3 finish, 4 cancel.
 * Begin offset: bit0 assumed, bit1 legacy reference batch, bit2 reset batches.
 * Model 0x0301 evaluates either batch as absolute values; no prior is required.
 * Begin points[0] first two words hold uint32 cell identity and sample token.
 * Append offset is point index; other begin point words are reserved.
 */
typedef struct {
    uint8_t op,count;
    uint16_t offset;
    float temperature,soc,soh;
    LP_Point points[4];
} LP_ReplayRequest;
typedef struct {
    uint8_t version,state,last_op,error;
    uint32_t sequence;
    uint16_t received,reserved;
} LP_ReplayAck;
#pragma pack(pop)
extern LP_CudSummary gLP_CudSummary;
extern LP_CudDetail gLP_CudDetails[LP_CHANNELS];
extern LP_ReplayRequest gLP_ReplayRequest;
extern LP_ReplayAck gLP_ReplayAck;
void SSP_LP_Init(void);
void SSP_LP_BeginScan(void);
void SSP_LP_RecordPoint(uint8_t channel, float hz, float real, float imag);
void SSP_LP_Reset(uint8_t status, uint16_t reason);
bool SSP_LP_EndScan(void);
void SSP_LP_Process(void);
void SSP_LP_ReplayWritten(void);
uint8_t SSP_LP_ReplayBusy(void);
#endif
