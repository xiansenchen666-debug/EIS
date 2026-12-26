/* MCU integration. No host-provided result, threshold, or model is accepted.
 * 0xBB summary, 0xBC channel selector, 0xBD selected channel evidence.
 */
#include "SSP_LITHIUM_PLATING_SERVICE.h"
#include "SSP_EIS.h"
#include "SSP_DR19_CONFIG.h"
#include "SOC_Interface.h"
#include "data_center.h"
#include "ProjectConfig.h"
#include <string.h>
#include <math.h>
LP_CudSummary gLP_CudSummary;
volatile uint8_t gLP_CudSelector;
LP_CudDetail gLP_CudDetail;
LP_ReplayRequest gLP_ReplayRequest;
LP_ReplayAck gLP_ReplayAck;
static LP_Result sResult[LP_CHANNELS];
static LP_Work sWork;
static LP_Context sContext;
static uint8_t sPending,sCell,sStarted,sScanActive,sQueued;
static uint32_t sQuietStart,sLastIdleTick;
static float sQuietTemp;
static uint8_t sQuietValid;
static uint32_t sReplayLastWrite;

static void publish(uint8_t ch) {
    LP_CudCell *d=&gLP_CudSummary.cells[ch]; const LP_Result *r=&sResult[ch];
    d->status=r->status;d->point_count=r->point_count;d->reasons=r->reasons;
    d->trigger_mask=r->trigger_mask;d->valid_mask=r->valid_mask;
    d->score=r->combined_score;d->fit_error_pct=r->fit_error_pct;
    gLP_CudSummary.sequence++;
}
void SSP_LP_RefreshDetail(void) {
    uint8_t ch=gLP_CudSelector; const LP_Result *r;
    memset(&gLP_CudDetail,0,sizeof(gLP_CudDetail));
    gLP_CudDetail.sequence=gLP_CudSummary.sequence;gLP_CudDetail.channel=ch;
    if(ch>=gLP_CudSummary.cell_count || ch>=LP_CHANNELS) {gLP_CudDetail.status=LP_EMPTY;return;}
    r=&sResult[ch];gLP_CudDetail.status=r->status;
    gLP_CudDetail.valid_mask=r->valid_mask;gLP_CudDetail.baseline_mask=r->baseline_mask;
    gLP_CudDetail.trigger_mask=r->trigger_mask;gLP_CudDetail.reasons=r->reasons;
    memcpy(gLP_CudDetail.value,r->value,sizeof(r->value));
    memcpy(gLP_CudDetail.baseline,r->baseline,sizeof(r->baseline));
    memcpy(gLP_CudDetail.score,r->score,sizeof(r->score));
}
void SSP_LP_Reset(uint8_t status,uint16_t reason) {
    unsigned i; sPending=0u;sStarted=0u;sScanActive=0u;sQueued=0u;
    memset(sResult,0,sizeof(sResult));
    gLP_CudSummary.reserved=0u;gLP_ReplayAck.state=0u;
    gLP_CudSummary.cell_count=SSP_EIS_GetCellCount();gLP_CudSummary.active_cell=255u;
    for(i=0;i<LP_CHANNELS;i++) {sResult[i].status=status;sResult[i].reasons=reason;publish((uint8_t)i);}
}
void SSP_LP_Init(void) {
    memset(&gLP_CudSummary,0,sizeof(gLP_CudSummary));
    gLP_CudSummary.protocol_version=1u;gLP_CudSummary.model_version=LP_MODEL_VERSION;
    gLP_ReplayAck.version=1u;
    SSP_LP_Reset(LP_EMPTY,0u);
}
void SSP_LP_BeginScan(void) {
    uint32_t now=sys_gettick();
    SSP_LP_Reset(LP_COLLECTING,LP_REASON_INCOMPLETE);sScanActive=1u;
    sContext.temperature=(float)gDataCenter.FeatTemp.t_min;
    sContext.soc=(float)gDataCenter.FeatSOC.soc;
    sContext.soh=(float)gDataCenter.FeatSOC.soh;
    sContext.invalid_reasons=0u;
    if(!DR19_LP_BASELINE_CELL_MATCH) sContext.invalid_reasons|=LP_REASON_FAMILY;
    if(!gDataCenter.FeatSOC.soc_stat) sContext.invalid_reasons|=LP_REASON_SOC;
    /* SOC code substitutes 100% when capacity history is absent. That default
     * must not silently qualify as measured SOH for an aging comparison. */
    if(!DR19_LP_SOH_CALIBRATED) sContext.invalid_reasons|=LP_REASON_SOH;
    if(!DataCenter_AreNtcSamplesFreshValid()) sContext.invalid_reasons|=LP_REASON_TEMP;
    if(!sQuietValid || (uint32_t)(now-sQuietStart)<DR19_LP_REST_MS ||
       (uint32_t)(now-sLastIdleTick)>1500u) sContext.invalid_reasons|=LP_REASON_REST;
    gLP_CudSummary.temperature=sContext.temperature;
    gLP_CudSummary.soc=sContext.soc;gLP_CudSummary.soh=sContext.soh;
}
void SSP_LP_PointReady(float frequency) {
    uint16_t old_reasons=sContext.invalid_reasons;unsigned i;
    /* Frozen pre-scan SOC/SOH. EIS task suspends the normal SOC validity flag.
     * Temperature is sampled during the scan and deviations invalidate it. */
    if(!sScanActive) return;
    if(!DataCenter_AreNtcSamplesFreshValid() ||
       fabsf((float)gDataCenter.FeatTemp.t_min-sContext.temperature)>1.0f)
        sContext.invalid_reasons|=LP_REASON_TEMP|LP_REASON_CHANGED;
    if(DataCenter_IsCurrentSampleFreshValid() &&
       fabsf((float)DataCenter_GetBqProtectionCurrentMa())>DR19_LP_REST_CURRENT_MA)
        sContext.invalid_reasons|=LP_REASON_REST|LP_REASON_CHANGED;
    if(sContext.invalid_reasons!=old_reasons) {
        for(i=0;i<sCell && i<LP_CHANNELS;i++) {
            sResult[i].status=LP_CONDITIONS;sResult[i].reasons|=sContext.invalid_reasons;
            sResult[i].trigger_mask=0u;publish((uint8_t)i);
        }
    }
    if(frequency<=.1001f && !sQueued) {
        sPending=1u;sQueued=1u;sCell=0u;sStarted=0u;
    }
}
void SSP_LP_Process(void) {
    uint32_t now=sys_gettick();
    if(gLP_ReplayAck.state==1u && (uint32_t)(now-sReplayLastWrite)>30000u) {
        SSP_LP_Reset(LP_ABORTED,LP_REASON_INCOMPLETE);gLP_ReplayAck.error=6u;
    }
    /* Track actual quiet time in MCU; never infer it from a PC checkbox. */
    if(!SSP_EIS_IsMeasuringExclusive()) {
        uint8_t good=(uint8_t)(SSP_EIS_IsBqReady() && DataCenter_IsCurrentSampleFreshValid() && DataCenter_AreNtcSamplesFreshValid() &&
            fabsf((float)DataCenter_GetBqProtectionCurrentMa())<=DR19_LP_REST_CURRENT_MA);
        float temp=(float)gDataCenter.FeatTemp.t_min;
        if(!good) sQuietValid=0u;
        else if(!sQuietValid || (uint32_t)(now-sLastIdleTick)>1500u || fabsf(temp-sQuietTemp)>1.0f) {
            sQuietValid=1u;sQuietStart=now;sQuietTemp=temp;
        }
        sLastIdleTick=now;
    }
    if(!sPending || SSP_EIS_IsMeasuringExclusive()) return;
    if(sCell>=gLP_CudSummary.cell_count || sCell>=LP_CHANNELS) {
        sPending=0u;sScanActive=0u;gLP_CudSummary.active_cell=255u;
        if(gLP_CudSummary.reserved&1u) gLP_ReplayAck.state=3u;
        return;
    }
    gLP_CudSummary.active_cell=sCell;
    if(!sStarted) {
        LP_Point points[32];uint8_t i,n=0u; tSSPEisResult_t eis;
        if(gLP_CudSummary.reserved&1u) {
            LP_Begin(SSP_EIS_ReplayBuffer(),gLP_ReplayAck.received,&sResult[sCell],&sWork);
        } else {
            for(i=0;i<SSP_EIS_GetSweepPointCount() && n<32u;i++) {
                if(SSP_EIS_GetSweepResult(i,sCell,&eis)) {
                    points[n].hz=eis.frequency_hz;points[n].real=eis.real;points[n].imag=eis.imag;n++;
                }
            }
            LP_Begin(points,n,&sResult[sCell],&sWork);
        }
        sStarted=1u;publish(sCell);
    }
    if(LP_Step(&sResult[sCell],&sWork)) {
        LP_Classify(&sContext,&sResult[sCell]);publish(sCell);sCell++;sStarted=0u;
    }
}
uint8_t SSP_LP_ReplayBusy(void) {return (uint8_t)(gLP_ReplayAck.state==1u || gLP_ReplayAck.state==2u);}
void SSP_LP_ReplayWritten(void) {
    LP_ReplayRequest *q=&gLP_ReplayRequest;
    gLP_ReplayAck.last_op=q->op;gLP_ReplayAck.error=0u;
    if(SSP_EIS_IsMeasuringExclusive()) {gLP_ReplayAck.error=1u;return;}
    if(q->op==1u) {
        if(!isfinite(q->temperature)||!isfinite(q->soc)||!isfinite(q->soh) || q->soc<0.0f || q->soc>100.0f || q->soh<0.0f || q->soh>100.0f) {gLP_ReplayAck.error=2u;return;}
        if(!SSP_EIS_ReplayBegin()) {gLP_ReplayAck.error=1u;return;}
        SSP_LP_Reset(LP_COLLECTING,LP_REASON_INCOMPLETE);
        gLP_CudSummary.cell_count=1u;gLP_CudSummary.reserved=(uint16_t)(1u|((q->offset&1u)<<1u));
        sContext.temperature=q->temperature;sContext.soc=q->soc;sContext.soh=q->soh;sContext.invalid_reasons=0u;
        gLP_CudSummary.temperature=q->temperature;gLP_CudSummary.soc=q->soc;gLP_CudSummary.soh=q->soh;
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
        if(gLP_ReplayAck.state!=1u || gLP_ReplayAck.received<12u) {gLP_ReplayAck.error=3u;return;}
        sPending=1u;sCell=0u;sStarted=0u;gLP_ReplayAck.state=2u;
    } else if(q->op==4u) SSP_LP_Reset(LP_ABORTED,LP_REASON_INCOMPLETE);
    else {gLP_ReplayAck.error=5u;return;}
    sReplayLastWrite=sys_gettick();
}
