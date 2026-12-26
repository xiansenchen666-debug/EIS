#ifndef SSP_LITHIUM_PLATING_SERVICE_H
#define SSP_LITHIUM_PLATING_SERVICE_H
#include "SSP_LITHIUM_PLATING.h"
#define LP_CHANNELS 13u
#define LP_REPLAY_POINTS 96u
#pragma pack(push,1)
typedef struct {
    uint8_t status, point_count;
    uint16_t reasons, trigger_mask, valid_mask;
    float score, fit_error_pct;
} LP_CudCell;
typedef struct {
    uint16_t protocol_version, model_version;
    uint32_t sequence;
    uint8_t cell_count, active_cell;
    uint16_t reserved;
    float temperature, soc, soh;
    LP_CudCell cells[LP_CHANNELS];
} LP_CudSummary;
typedef struct {
    uint32_t sequence;
    uint8_t channel, status;
    uint16_t valid_mask, baseline_mask, trigger_mask, reasons;
    float value[LP_FEATURE_COUNT], baseline[LP_FEATURE_COUNT], score[LP_FEATURE_COUNT];
} LP_CudDetail;
/* 0xBE transaction: op 1 begin, 2 append, 3 finish, 4 cancel.
 * Begin offset bit0 marks assumed lab conditions; append offset is point index.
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
extern volatile uint8_t gLP_CudSelector;
extern LP_CudDetail gLP_CudDetail;
extern LP_ReplayRequest gLP_ReplayRequest;
extern LP_ReplayAck gLP_ReplayAck;
void SSP_LP_Init(void);
void SSP_LP_BeginScan(void);
void SSP_LP_Reset(uint8_t status, uint16_t reason);
void SSP_LP_PointReady(float frequency);
void SSP_LP_Process(void);
void SSP_LP_RefreshDetail(void);
void SSP_LP_ReplayWritten(void);
uint8_t SSP_LP_ReplayBusy(void);
#endif
