#include "SSP_PLATING_Z1.h"
#include "SSP_LITHIUM_PLATING_RAW_DATA.h"
#include <math.h>
#include <string.h>
static const float lp_frequency[4]={1.0f,10.0f,100.0f,1000.0f};
typedef char LP_CheckFrequencyPolicy[(LP_REQUIRED_FREQUENCIES>=1u && LP_REQUIRED_FREQUENCIES<=4u)?1:-1];
static uint8_t lp_source_check;
/* One-time source-table validation also keeps all source features in Flash. */
static int lp_sources_valid(void){
    unsigned i,k,known=0;
    if(lp_source_check)return lp_source_check==1u;
    lp_source_check=2u;
    for(i=0;i<LP_RAW_SPECTRUM_COUNT;i++){
        for(k=0;k<LP_FEATURES;k++)if(!isfinite(lp_raw_spectra[i].value[k]))return 0;
        if(lp_raw_spectra[i].has_soh)known++;
    }
    if(known!=LP_RAW_KNOWN_SOH_COUNT)return 0;
    lp_source_check=1u;return 1;
}
static float lp_max(float a,float b){return a>b?a:b;}
float LP_Median(float *p,unsigned n){
    unsigned i,j;float v;
    for(i=1;i<n;i++){v=p[i];j=i;while(j && p[j-1]>v){p[j]=p[j-1];j--;}p[j]=v;}
    return n&1u?p[n/2u]:.5f*(p[n/2u-1u]+p[n/2u]);
}
uint16_t LP_RawCount(void){return LP_RAW_SPECTRUM_COUNT;}
uint8_t LP_RawFeatureAt(uint16_t s,uint8_t f,double *v){
    if(s>=LP_RAW_SPECTRUM_COUNT || f>=LP_FEATURES || !v)return 0;
    *v=lp_raw_spectra[s].value[f];return 1;
}
uint8_t LP_RawPointAt(uint16_t s,uint8_t p,double *f,double *real){
    if(s>=LP_RAW_SPECTRUM_COUNT || p>=4u || !f || !real)return 0;
    *f=(double)lp_frequency[p];*real=lp_raw_spectra[s].value[p]/1000.0;return 1;
}
/* Piecewise multilinear interpolation: bracket temperature/SOC, interpolate
 * SOH within each supporting profile, then blend the nonzero-weight corners.
 * Exact nodes retain their source values. Never extrapolate beyond evidence. */
static int lp_expected(unsigned profile,float soh,float *c,float *lo,float *hi){
    const LP_NormalProfile *p;
    const LP_NormalNode *a=NULL,*b=NULL,*node;
    unsigned i,k;float w;
    if(profile>=LP_NORMAL_PROFILE_COUNT || !isfinite(soh))return 0;
    p=&lp_normal_profiles[profile];
    for(i=0;i<p->count;i++){
        node=&lp_normal_nodes[p->first+i];
        if(node->cells<2u)continue;
        if(node->soh<=soh && (!a || node->soh>a->soh))a=node;
        if(node->soh>=soh && (!b || node->soh<b->soh))b=node;
    }
    if(!a || !b)return 0;
    w=a==b?0.0f:(soh-a->soh)/(b->soh-a->soh);
    for(k=0;k<LP_FEATURES;k++){
        c[k]=a->center[k]+w*(b->center[k]-a->center[k]);
        lo[k]=a->low[k]+w*(b->low[k]-a->low[k]);
        hi[k]=a->high[k]+w*(b->high[k]-a->high[k]);
    }
    return 1;
}
uint8_t LP_GetBaseline(float t,float soc,float soh,float *c,float *lo,float *hi,float *noise){
    float ts[2]={-1e30f,1e30f},ss[2]={-1e30f,1e30f},wt,ws,weight;
    float corner_c[LP_FEATURES],corner_lo[LP_FEATURES],corner_hi[LP_FEATURES];
    unsigned i,j,k,p;
    if(!c || !lo || !hi || !noise || !isfinite(t) || !isfinite(soc) || !isfinite(soh))return 0;
    if(soc<0.0f || soc>100.0f || soh<0.0f || soh>100.0f)return 0;
    for(p=0;p<LP_NORMAL_PROFILE_COUNT;p++){
        float pt=lp_normal_profiles[p].temperature,ps=lp_normal_profiles[p].soc;
        if(pt<=t && pt>ts[0])ts[0]=pt;
        if(pt>=t && pt<ts[1])ts[1]=pt;
        if(ps<=soc && ps>ss[0])ss[0]=ps;
        if(ps>=soc && ps<ss[1])ss[1]=ps;
    }
    if(ts[0]==-1e30f || ts[1]==1e30f || ss[0]==-1e30f || ss[1]==1e30f)return 0;
    wt=ts[0]==ts[1]?0.0f:(t-ts[0])/(ts[1]-ts[0]);
    ws=ss[0]==ss[1]?0.0f:(soc-ss[0])/(ss[1]-ss[0]);
    for(k=0;k<LP_FEATURES;k++)c[k]=lo[k]=hi[k]=noise[k]=0.0f;
    for(i=0;i<2u;i++)for(j=0;j<2u;j++){
        weight=(i?wt:1.0f-wt)*(j?ws:1.0f-ws);
        if(weight<=0.0f)continue;
        for(p=0;p<LP_NORMAL_PROFILE_COUNT;p++)
            if(lp_normal_profiles[p].temperature==ts[i] && lp_normal_profiles[p].soc==ss[j])break;
        if(p>=LP_NORMAL_PROFILE_COUNT || !lp_expected(p,soh,corner_c,corner_lo,corner_hi))return 0;
        for(k=0;k<LP_FEATURES;k++){
            c[k]+=weight*corner_c[k];lo[k]+=weight*corner_lo[k];hi[k]+=weight*corner_hi[k];
            noise[k]+=weight*lp_normal_profiles[p].noise[k];
        }
    }
    return 1;
}
static int lp_at_frequency(const LP_Point *p,unsigned n,float f,float *real,float *imag){
    float lower=0,upper=1e30f,exact=0,best=1e30f,r[32],im[32],rv[2],iv[2],ends[2],weight;
    unsigned i,k,m;
    for(i=0;i<n;i++){
        float hz=p[i].hz,dist;
        if(!isfinite(hz)||hz<=0)return 0;
        dist=fabsf(hz-f);
        if(dist<=f*1e-5f && dist<best){exact=hz;best=dist;}
        if(hz<=f && hz>lower)lower=hz;
        if(hz>=f && hz<upper)upper=hz;
    }
    if(exact){lower=exact;upper=exact;}
    if(!lower || upper>3500.1f || upper/lower>3.236f)return 0;
    ends[0]=lower;ends[1]=upper;
    for(k=0;k<2u;k++){
        m=0;
        for(i=0;i<n;i++)if(p[i].hz==ends[k]){
            if(m>=32u || !isfinite(p[i].real)||!isfinite(p[i].imag)||p[i].real<=0)return 0;
            r[m]=p[i].real;im[m]=p[i].imag;m++;
        }
        if(!m)return 0;
        rv[k]=LP_Median(r,m);iv[k]=LP_Median(im,m);
    }
    weight=lower==upper?0.0f:logf(f/lower)/logf(upper/lower);
    *real=1000.0f*(rv[0]+weight*(rv[1]-rv[0]));
    *imag=1000.0f*(iv[0]+weight*(iv[1]-iv[0]));
    return isfinite(*real)&&isfinite(*imag);
}
/* Shared three-frequency feature extraction for the live scan and replay. */
uint8_t LP_ExtractFeatures(const LP_Point *points, uint16_t count, float *values)
{
    unsigned i;
    if (!points || !values || !count || count > 512u) return 0u;
    for (i = 0u; i < LP_ACTIVE_FREQUENCIES; i++) {
        if (!lp_at_frequency(points, count, lp_frequency[i],
                             &values[i], &values[i + LP_FREQUENCIES]))
            return 0u;
    }
    return 1u;
}

void LP_Begin(const LP_Point *p,uint16_t n,const LP_Context *ctx,LP_Result *r,LP_Work *w){
    unsigned i;float scale;
    memset(r,0,sizeof(*r));memset(w,0,sizeof(*w));w->finished=1u;
    r->status=LP_BAD_SPECTRUM;r->reasons=LP_REASON_SPECTRUM;
    r->point_count=(uint8_t)(n>255u?255u:n);
    if(!ctx || !LP_ExtractFeatures(p,n,r->value))return;
    r->status=LP_CONDITIONS;r->reasons=ctx->invalid_reasons;
    if(ctx->invalid_reasons)return;
    if(!lp_sources_valid()){r->reasons=LP_REASON_MODEL;return;}
    if(!isfinite(ctx->temperature)||!isfinite(ctx->soc)||!isfinite(ctx->soh)){
        r->reasons=LP_REASON_TEMP|LP_REASON_SOC|LP_REASON_SOH;return;
    }
    if(!LP_GetBaseline(ctx->temperature,ctx->soc,ctx->soh,r->normal,r->lower,r->upper,w->noise)){
        r->status=LP_RANGE;r->reasons=LP_REASON_RANGE|LP_REASON_MODEL;return;
    }
    w->profile=UINT16_MAX; /* Interpolated context; no single profile index. */
    for(i=0;i<LP_FEATURES;i++){
        if(i%4u>=LP_ACTIVE_FREQUENCIES) continue;
        /* Absolute residual; LP_Classify applies repeat averaging and votes. */
        r->residual[i]=r->value[i]-r->normal[i];
        r->tolerance[i]=(r->residual[i]<0?r->normal[i]-r->lower[i]:r->upper[i]-r->normal[i])+w->noise[i];
        scale=lp_max(fabsf(r->normal[i]),LP_PERCENT_SCALE_FLOOR_MOHM);
        r->deviation_pct[i]=100.0f*r->residual[i]/scale;
        r->threshold_pct[i]=100.0f*r->tolerance[i]/scale;
    }
    r->status=LP_COMPUTING;r->reasons=0;r->flags=LP_HAS_BASELINE;
}
uint8_t LP_Step(LP_Result *r,LP_Work *w){(void)r;return w->finished;}
static int lp_duplicate(const uint32_t *tokens,unsigned n,uint32_t token){
    unsigned i;if(!token)return 0;for(i=0;i<n;i++)if(tokens[i]==token)return 1;return 0;
}
void LP_Classify(const LP_Context *ctx,LP_History *h,LP_Result *r,const LP_Work *w,uint8_t mode,uint32_t token){
    unsigned n,i,j,frequency_count=0;
    float scale,ratio,population,*mean,*soh,*temperature,*soc;
    uint32_t *tokens;uint16_t *count;
    float scores[4]={0,0,0,0};
    if(r->status!=LP_COMPUTING)return;
    if(!ctx || !h || !w){r->status=LP_CONDITIONS;r->reasons=LP_REASON_MODEL;return;}
    if(ctx->invalid_reasons){r->status=LP_CONDITIONS;r->reasons=ctx->invalid_reasons;return;}
    if(mode>LP_LIVE){r->status=LP_CONDITIONS;r->reasons=LP_REASON_MODEL;return;}
    /* Preserve old replay bit1 as a separate averaging bank. Both banks are
     * evaluated independently against the current normal envelope. */
    if(mode==LP_ADD_REFERENCE){
        mean=h->reference;tokens=h->reference_tokens;count=&h->reference_count;
        soh=&h->reference_soh;temperature=&h->reference_temperature;soc=&h->reference_soc;
    }else{
        mean=h->current;tokens=h->current_tokens;count=&h->current_count;
        soh=&h->current_soh;temperature=&h->current_temperature;soc=&h->current_soc;
    }
    /* Live scans never reuse an earlier scan or another channel. Replay
     * averages only explicitly identified repeats at the same conditions. */
    if(mode==LP_LIVE || fabsf(ctx->soh-*soh)>.01f ||
       fabsf(ctx->temperature-*temperature)>.01f || fabsf(ctx->soc-*soc)>.01f || !token)*count=0;
    n=*count;
    if(n>LP_HISTORY_REPEATS){r->status=LP_CONDITIONS;r->reasons=LP_REASON_REPEAT;return;}
    if(lp_duplicate(tokens,n,token))r->flags|=LP_DUPLICATE;
    else{
        if(n>=LP_HISTORY_REPEATS){r->status=LP_CONDITIONS;r->reasons=LP_REASON_REPEAT;return;}
        for(i=0;i<LP_FEATURES;i++)mean[i]=n?mean[i]+(r->value[i]-mean[i])/(float)(n+1u):r->value[i];
        tokens[n]=token;(*count)++;
    }
    /* Keep the initial batch conditions as anchor, avoiding slow drift
     * accumulating across individually small changes. */
    if(!n){*soh=ctx->soh;*temperature=ctx->temperature;*soc=ctx->soc;}
    r->current_count=*count;r->flags|=LP_ABSOLUTE_COMPARISON;
    for(i=0;i<LP_FEATURES;i++){
        if(i%4u>=LP_ACTIVE_FREQUENCIES) continue;
        r->value[i]=mean[i];r->residual[i]=r->value[i]-r->normal[i];
        population=r->residual[i]<0?r->normal[i]-r->lower[i]:r->upper[i]-r->normal[i];
        /* Match the approved absolute-value analysis: [low-noise, high+noise].
         * Neither population spread nor repeat allowance shrinks with count. */
        r->tolerance[i]=lp_max(0.0f,population)+w->noise[i];
        scale=lp_max(fabsf(r->normal[i]),LP_PERCENT_SCALE_FLOOR_MOHM);
        r->deviation_pct[i]=100.0f*r->residual[i]/scale;
        r->threshold_pct[i]=100.0f*r->tolerance[i]/scale;
        ratio=fabsf(r->residual[i])/r->tolerance[i];
        if(!isfinite(ratio) || !isfinite(r->deviation_pct[i]) || r->tolerance[i]<=0.0f){
            r->status=LP_BAD_SPECTRUM;r->reasons=LP_REASON_SPECTRUM;
            r->score=0.0f;r->feature_mask=0u;r->frequency_mask=0u;return;
        }
        j=i%4u;scores[j]=lp_max(scores[j],ratio);
        if(ratio>1.0f){r->feature_mask=(uint8_t)(r->feature_mask|(1u<<i));r->frequency_mask=(uint8_t)(r->frequency_mask|(1u<<j));}
    }
    /* Count each selected frequency once, even when both components deviate. */
    for(i=0;i<LP_ACTIVE_FREQUENCIES;i++){
        if(scores[i]>1.0f)frequency_count++;
    }
    r->score=(float)frequency_count;
    r->status=frequency_count>=LP_REQUIRED_FREQUENCIES?LP_SUSPECT:
              frequency_count?LP_SINGLE_FREQUENCY:LP_NO_DEVIATION;
}
