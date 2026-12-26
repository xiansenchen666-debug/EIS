/* MCU integration. No host-provided result, threshold, or model is accepted.
 * 0xBB reports only cell identity, suspicion state and degree.
 */
#include "SSP_LITHIUM_PLATING_SERVICE.h"
#include "SSP_EIS.h"
#include "ProjectConfig.h"
#include <string.h>
#include <math.h>
LP_CudSummary gLP_CudSummary;
LP_CudDetail gLP_CudDetails[LP_CHANNELS];
LP_ReplayRequest gLP_ReplayRequest;
LP_ReplayAck gLP_ReplayAck;
/* Results are published per cell immediately; reuse one detailed workspace. */
static LP_Result sResult;
static LP_Work sWork;
static LP_Context sContext;
/* Each target is independent; no full-spectrum or minimum-point requirement. */
#define LP_PEER_MIN_CHANNELS 5u
#define LP_PEER_MAD_FACTOR 4.4478f /* Three times the MAD-based scale estimate. */
#define LP_PEER_MIN_TOLERANCE_MOHM 0.5f
static float sPeerFeatures[LP_CHANNELS][LP_FEATURES];
static uint16_t sPeerValidMask[3];
static float sPeerHz[3];
#define LP_REPLAY_HISTORY_SLOTS 8u
static struct { uint32_t key,stamp;LP_History history; } sReplayHistory[LP_REPLAY_HISTORY_SLOTS];
static uint8_t sReplaySlot,sReplayMode;
static uint32_t sReplayKey,sReplayToken;
static uint8_t sPending,sCell,sStarted,sScanActive,sQueued;
static uint32_t sReplayLastWrite;

static void publish(uint8_t ch) {
    LP_CudCell *cell = &gLP_CudSummary.cells[ch];
    LP_CudDetail *detail = &gLP_CudDetails[ch];
    const LP_Result *result = &sResult;
    unsigned i;
    bool classified = result->status == LP_NO_DEVIATION ||
                      result->status == LP_SINGLE_FREQUENCY ||
                      result->status == LP_SUSPECT;
    cell->cell_identity = (gLP_CudSummary.source_flags & 1u) ?
                          sReplayKey : (uint32_t)(ch + 1u);
    cell->state = !classified ? LP_REPORT_PENDING :
                  result->status == LP_NO_DEVIATION ? LP_REPORT_CLEAR : LP_REPORT_SUSPECT;
    cell->degree = classified ? result->score : 0.0f;
    gLP_CudSummary.sequence++;
    memset(detail, 0, sizeof(*detail));
    detail->version = (gLP_CudSummary.source_flags & 1u) ? 1u : 5u;
    detail->channel = ch;
    detail->state = cell->state;
    detail->grade = (uint8_t)cell->degree;
    detail->cell_identity = cell->cell_identity;
    detail->sequence = gLP_CudSummary.sequence;
    detail->reasons = result->reasons;
    if (classified) {
        detail->frequency_mask = result->frequency_mask & 7u;
        detail->feature_mask = (result->feature_mask & 7u) |
                               ((result->feature_mask >> 1u) & 0x38u);
        for (i = 0u; i < 6u; i++) {
            unsigned source = i < 3u ? i : i + 1u;
            detail->residual_mohm[i] = result->residual[source];
            detail->deviation_pct[i] = result->deviation_pct[source];
            detail->threshold_pct[i] = result->threshold_pct[source];
        }
    }
}
void SSP_LP_Reset(uint8_t status,uint16_t reason) {
    unsigned i; sPending=0u;sStarted=0u;sScanActive=0u;sQueued=0u;
    memset(&sResult,0,sizeof(sResult));
    if (status == LP_EMPTY) memset(sReplayHistory, 0, sizeof(sReplayHistory));
    memset(sPeerValidMask, 0, sizeof(sPeerValidMask));
    memset(sPeerFeatures, 0, sizeof(sPeerFeatures));
    memset(sPeerHz, 0, sizeof(sPeerHz));
    gLP_CudSummary.model_version = LP_PEER_MODEL_VERSION;
    gLP_CudSummary.source_flags=0u;gLP_ReplayAck.state=0u;
    gLP_CudSummary.cell_count=SSP_EIS_GetCellCount();
    sResult.status=status;sResult.reasons=reason;
    for(i=0;i<LP_CHANNELS;i++) {publish((uint8_t)i);}
}
void SSP_LP_Init(void) {
    memset(&gLP_CudSummary,0,sizeof(gLP_CudSummary));
    gLP_CudSummary.protocol_version=LP_REPORT_PROTOCOL;
    memset(&gLP_ReplayAck,0,sizeof(gLP_ReplayAck));gLP_ReplayAck.version=2u;
    SSP_LP_Reset(LP_EMPTY,0u);
}
void SSP_LP_BeginScan(void) {
    SSP_LP_Reset(LP_COLLECTING, LP_REASON_INCOMPLETE);
    sScanActive = 1u;
}

/* Called directly for every measured channel, including arbitrary single points.
 * Do not depend on the full sweep's table/cache or invent an unmeasured point. */
void SSP_LP_RecordPoint(uint8_t channel, float hz, float real, float imag)
{
    static const float targets[3] = {1.0f, 10.0f, 100.0f};
    uint8_t f;
    (void)imag; /* Live screening uses real values only. */
    if (channel >= LP_CHANNELS || !isfinite(hz) || hz <= 0.0f ||
        SSP_LP_ReplayBusy()) return;
    for (f = 0u; f < 3u; f++) {
        if (fabsf(hz - targets[f]) > targets[f] * LP_PEER_FREQ_REL_TOLERANCE)
            continue;
        if (sPeerHz[f] && fabsf(hz - targets[f]) > fabsf(sPeerHz[f] - targets[f]))
            continue;
        if (hz != sPeerHz[f]) {
            sPeerValidMask[f] = 0u; /* Never mix channels measured at different Hz. */
            sPeerHz[f] = hz;
        }
        sPeerValidMask[f] &= (uint16_t)~(1u << channel);
        if (!isfinite(real) || real <= 0.0f || !isfinite(real * 1000.0f)) continue;
        sPeerFeatures[channel][f] = real * 1000.0f;
        sPeerValidMask[f] |= (uint16_t)(1u << channel);
    }
}

static uint8_t peer_reference(float *values, uint8_t count, uint8_t channels,
                              float *center, float *tolerance)
{
    uint8_t i;
    if (count < LP_PEER_MIN_CHANNELS || count <= channels / 2u) return 0u;
    *center = LP_Median(values, count);
    for (i = 0u; i < count; i++) values[i] = fabsf(values[i] - *center);
    *tolerance = fmaxf(LP_PEER_MIN_TOLERANCE_MOHM,
                       LP_PEER_MAD_FACTOR * LP_Median(values, count));
    return 1u;
}

static void publish_peer_results(uint8_t channels)
{
    float center[LP_FEATURES] = {0}, tolerance[LP_FEATURES] = {0};
    float scratch[LP_CHANNELS], rct[LP_CHANNELS] = {0};
    float rct_center = 0.0f, rct_tolerance = 0.0f;
    uint8_t channel, feature, f, n, reference_mask = 0u, rct_reference;
    uint16_t rct_mask = sPeerValidMask[0] & sPeerValidMask[2];
    for (feature = 0u; feature < 3u; feature++) {
        f = feature % LP_FREQUENCIES;
        if (f >= 3u) continue;
        n = 0u;
        for (channel = 0u; channel < channels; channel++)
            if (sPeerValidMask[f] & (1u << channel))
                scratch[n++] = sPeerFeatures[channel][feature];
        if (peer_reference(scratch, n, channels, &center[feature], &tolerance[feature]))
            reference_mask |= (uint8_t)(1u << f);
    }
    n = 0u;
    for (channel = 0u; channel < channels; channel++) {
        if (!(rct_mask & (1u << channel))) continue;
        rct[channel] = sPeerFeatures[channel][0] - sPeerFeatures[channel][2];
        scratch[n++] = rct[channel];
    }
    rct_reference = peer_reference(scratch, n, channels, &rct_center, &rct_tolerance);
    for (channel = 0u; channel < channels; channel++) {
        LP_CudDetail *detail;
        uint8_t available = 0u, evaluated;
        memset(&sResult, 0, sizeof(sResult));
        for (f = 0u; f < 3u; f++)
            if (sPeerValidMask[f] & (1u << channel)) available |= (uint8_t)(1u << f);
        evaluated = available & reference_mask;
        if (!evaluated) {
            sResult.status = LP_CONDITIONS;
            sResult.reasons = available ? LP_REASON_REFERENCE : LP_REASON_TARGET_MISSING;
        } else {
            for (feature = 0u; feature < 3u; feature++) {
                float residual, scale;
                f = feature % LP_FREQUENCIES;
                if (f >= 3u || !(evaluated & (1u << f))) continue;
                residual = sPeerFeatures[channel][feature] - center[feature];
                scale = fmaxf(LP_PEER_MIN_TOLERANCE_MOHM, fabsf(center[feature]));
                sResult.residual[feature] = residual;
                sResult.deviation_pct[feature] = 100.0f * residual / scale;
                sResult.threshold_pct[feature] = 100.0f * tolerance[feature] / scale;
                if (residual < -tolerance[feature]) {
                    sResult.feature_mask |= (uint8_t)(1u << feature);
                    sResult.frequency_mask |= (uint8_t)(1u << f);
                }
            }
            for (f = 0u; f < 3u; f++)
                if (sResult.frequency_mask & (1u << f)) sResult.score += 1.0f;
            /* Rct is the fourth independent vote, once its pair and reference exist. */
            if (rct_reference && (rct_mask & (1u << channel)) &&
                (rct[channel] - rct_center) < -rct_tolerance)
                sResult.score += 1.0f;
            sResult.status = sResult.score > 0.0f ? LP_SUSPECT : LP_NO_DEVIATION;
        }
        publish(channel);
        detail = &gLP_CudDetails[channel];
        detail->available_mask = available;
        detail->evaluated_mask = evaluated;
        for (f = 0u; f < 3u; f++)
            if (available & (1u << f))
                detail->frequency_millihz[f] = (uint32_t)lroundf(sPeerHz[f] * 1000.0f);
        if (rct_mask & (1u << channel)) {
            detail->rct_mohm = rct[channel];
            detail->rct_state = 1u;
            if (rct_reference) {
                float scale = fmaxf(LP_PEER_MIN_TOLERANCE_MOHM, fabsf(rct_center));
                detail->rct_reference_mohm = rct_center;
                detail->rct_delta_mohm = rct[channel] - rct_center;
                detail->rct_deviation_pct = 100.0f * detail->rct_delta_mohm / scale;
                detail->rct_threshold_pct = 100.0f * rct_tolerance / scale;
                detail->rct_state = detail->rct_delta_mohm < -rct_tolerance ? 3u : 2u;
            }
        }
    }
}

bool SSP_LP_EndScan(void) {
    if (!sScanActive || SSP_LP_ReplayBusy()) return false;
    if (!sQueued) {
        sPending=1u;sQueued=1u;sCell=0u;sStarted=0u;
    }
    return true;
}
void SSP_LP_Process(void) {
    uint32_t now=sys_gettick();
    if(gLP_ReplayAck.state==1u && (uint32_t)(now-sReplayLastWrite)>30000u) {
        SSP_LP_Reset(LP_ABORTED,LP_REASON_INCOMPLETE);gLP_ReplayAck.error=6u;
    }
    if(!sPending || SSP_EIS_IsMeasuringExclusive()) return;
    if (!(gLP_CudSummary.source_flags & 1u)) {
        uint8_t channels = gLP_CudSummary.cell_count;
        if (channels > LP_CHANNELS) channels = LP_CHANNELS;
        publish_peer_results(channels);
        sPending = 0u;
        sQueued = 0u; /* Later single points in this acquisition may update it. */
        return;
    }
    if (sCell >= gLP_CudSummary.cell_count) {
        sPending = 0u;
        gLP_ReplayAck.state = 3u;
        return;
    }
    if (!sStarted) {
        LP_Begin(SSP_EIS_ReplayBuffer(), gLP_ReplayAck.received, &sContext, &sResult, &sWork);
        sStarted = 1u;
        publish(sCell);
    }
    if (LP_Step(&sResult, &sWork)) {
        LP_Classify(&sContext, &sReplayHistory[sReplaySlot].history, &sResult, &sWork, sReplayMode, sReplayToken);
        publish(sCell);
        sCell++;
        sStarted = 0u;
    }
}
uint8_t SSP_LP_ReplayBusy(void) {return (uint8_t)(gLP_ReplayAck.state==1u || gLP_ReplayAck.state==2u);}
void SSP_LP_ReplayWritten(void) {
    LP_ReplayRequest *q=&gLP_ReplayRequest;
    gLP_ReplayAck.last_op=q->op;gLP_ReplayAck.error=0u;
    if(SSP_EIS_IsMeasuringExclusive()) {gLP_ReplayAck.error=1u;return;}
    if(q->op==1u) {
        unsigned i,selected=LP_REPLAY_HISTORY_SLOTS;uint32_t oldest=UINT32_MAX,key;
        if(SSP_LP_ReplayBusy()){gLP_ReplayAck.error=1u;return;}
        memcpy(&key,&q->points[0].hz,sizeof(key));
        if(!key){gLP_ReplayAck.error=2u;return;}
        if(!isfinite(q->temperature)||!isfinite(q->soc)||!isfinite(q->soh) || q->soc<0.0f || q->soc>100.0f || q->soh<0.0f || q->soh>100.0f) {gLP_ReplayAck.error=2u;return;}
        if(!SSP_EIS_ReplayBegin()) {gLP_ReplayAck.error=1u;return;}
        SSP_LP_Reset(LP_COLLECTING,LP_REASON_INCOMPLETE);
        for(i=0;i<LP_REPLAY_HISTORY_SLOTS;i++)if(sReplayHistory[i].key==key){selected=i;break;}
        if(selected==LP_REPLAY_HISTORY_SLOTS) {
            for(i=0;i<LP_REPLAY_HISTORY_SLOTS;i++) {
                if(!sReplayHistory[i].key){selected=i;break;}
                if(sReplayHistory[i].stamp<oldest){oldest=sReplayHistory[i].stamp;selected=i;}
            }
            memset(&sReplayHistory[selected],0,sizeof(sReplayHistory[selected]));
            sReplayHistory[selected].key=key;
        }
        if(q->offset&4u)memset(&sReplayHistory[selected].history,0,sizeof(LP_History));
        sReplaySlot=(uint8_t)selected;sReplayKey=key;
        memcpy(&sReplayToken,&q->points[0].real,sizeof(sReplayToken));
        sReplayMode=(q->offset&2u)?LP_ADD_REFERENCE:LP_COMPARE;
        sReplayHistory[selected].stamp=gLP_ReplayAck.sequence+1u;
        gLP_CudSummary.model_version = LP_MODEL_VERSION;
        gLP_CudSummary.cell_count=1u;gLP_CudSummary.source_flags=(uint8_t)(1u|((q->offset&1u)<<1u));
        publish(0u);
        sContext.temperature=q->temperature;sContext.soc=q->soc;sContext.soh=q->soh;sContext.invalid_reasons=0u;
        gLP_ReplayAck.state=1u;gLP_ReplayAck.received=0u;gLP_ReplayAck.sequence++;
    } else if(q->op==2u) {
        unsigned i;
        if(gLP_ReplayAck.state!=1u || q->offset!=gLP_ReplayAck.received) {gLP_ReplayAck.error=3u;return;}
        if(q->count==0u || q->count>4u || q->offset+q->count>LP_REPLAY_POINTS) {gLP_ReplayAck.error=4u;return;}
        for(i=0;i<q->count;i++) {
            if(!isfinite(q->points[i].hz)||q->points[i].hz<.03999f||q->points[i].hz>3500.1f || !isfinite(q->points[i].real)||!isfinite(q->points[i].imag)) {gLP_ReplayAck.error=2u;return;}
        }
        memcpy(&SSP_EIS_ReplayBuffer()[q->offset],q->points,(size_t)q->count*sizeof(LP_Point));
        gLP_ReplayAck.received=(uint16_t)(gLP_ReplayAck.received+q->count);
    } else if(q->op==3u) {
        if(gLP_ReplayAck.state!=1u || gLP_ReplayAck.received<1u) {gLP_ReplayAck.error=3u;return;}
        sPending=1u;sCell=0u;sStarted=0u;gLP_ReplayAck.state=2u;
    } else if(q->op==4u) SSP_LP_Reset(LP_ABORTED,LP_REASON_INCOMPLETE);
    else {gLP_ReplayAck.error=5u;return;}
    sReplayLastWrite=sys_gettick();
}
