#include "SSP_LITHIUM_PLATING.h"
#include <math.h>
#include <string.h>
#include "SSP_LITHIUM_PLATING_BASELINE.h"
#define LP_PI 3.14159265358979323846f
static float lp_max(float a, float b) { return a>b?a:b; }
static float lp_min(float a, float b) { return a<b?a:b; }
static void lp_put(LP_Result *o, unsigned k, float v) {
    if (isfinite(v)) { o->value[k]=v; o->valid_mask|=(uint16_t)(1u<<k); }
}
static int lp_sample(const LP_Point *p, unsigned n, float f, float *r, float *im) {
    int a=-1,b=-1; unsigned i; float t;
    for(i=0;i<n;i++) {
        if(p[i].hz<.03999f || p[i].hz>3500.1f) continue;
        if(p[i].hz<=f*1.00001f && (a<0 || p[i].hz>p[a].hz)) a=(int)i;
        if(p[i].hz>=f*.99999f && (b<0 || p[i].hz<p[b].hz)) b=(int)i;
    }
    if(a<0 || b<0) return 0;
    if(a==b) t=0.0f;
    else t=logf(f/p[a].hz)/logf(p[b].hz/p[a].hz);
    *r=1000.0f*(p[a].real+t*(p[b].real-p[a].real));
    *im=1000.0f*(p[a].imag+t*(p[b].imag-p[a].imag));
    return 1;
}
void LP_Begin(const LP_Point *p, uint16_t n, LP_Result *o, LP_Work *w) {
    unsigned i,j,used=0; float r[5],im[5],peak=0.0f,r0=0.0f;
    const float fs[5]={.1f,1.0f,10.0f,100.0f,1000.0f};
    memset(o,0,sizeof(*o)); memset(w,0,sizeof(*w));
    o->status=LP_BAD_SPECTRUM; o->reasons=LP_REASON_SPECTRUM;
    w->finished=1u; w->best_error=1.0e30f;
    if(!p || n<12u || n>512u) return;
    for(i=0;i<n;i++) {
        float nearest=1.0e30f; int b=-1;
        if(!isfinite(p[i].hz) || p[i].hz<=0.0f) return;
        if(p[i].hz<.03999f || p[i].hz>3500.1f) continue;
        if(!isfinite(p[i].real) || !isfinite(p[i].imag) || p[i].real<=0.0f) return;
        used++;
        for(j=0;j<n;j++) {
            if(i!=j && fabsf(p[i].hz-p[j].hz)<p[i].hz*1.0e-6f) return;
            if(p[j].hz>p[i].hz && p[j].hz<nearest) { nearest=p[j].hz; b=(int)j; }
        }
        if(p[i].hz<999.99f && (b<0 || log10f(nearest/p[i].hz)>.51f)) return;
        if(p[i].hz>=1.0f && p[i].hz<=1000.0f) peak=lp_max(peak,-1000.0f*p[i].imag);
        if(b>=0 && p[i].hz>=10.0f && nearest<=3500.1f && p[i].imag<=0.0f && p[b].imag>0.0f && r0==0.0f) {
            float t=-p[i].imag/(p[b].imag-p[i].imag);
            r0=1000.0f*(p[i].real+t*(p[b].real-p[i].real));
        }
    }
    o->point_count=(uint8_t)(used>255u?255u:used);
    if(used<12u) return;
    for(i=0;i<5u;i++) if(!lp_sample(p,n,fs[i],&r[i],&im[i])) return;
    if(r[1]<=r[4] || peak<=0.0f) return;
    lp_put(o,LP_SPAN1,r[1]-r[4]); lp_put(o,LP_SPAN10,r[2]-r[4]);
    if(r0>0.0f) { lp_put(o,LP_R0,r0); lp_put(o,LP_POL01,r[0]-r0); }
    lp_put(o,LP_PHASE1,atan2f(im[1],r[1])*180.0f/LP_PI);
    lp_put(o,LP_PHASE10,atan2f(im[2],r[2])*180.0f/LP_PI);
    lp_put(o,LP_PHASE100,atan2f(im[3],r[3])*180.0f/LP_PI);
    lp_put(o,LP_IM01,-im[0]); lp_put(o,LP_ARC_PEAK,peak);
    if(fabsf(r[0]-r[1])>.01f) lp_put(o,LP_LF_SLOPE,(-im[0]+im[1])/(r[0]-r[1]));
    for(i=0;i<LP_FIT_POINTS;i++) {
        float f=powf(10.0f,-1.0f+4.0f*(float)i/(float)(LP_FIT_POINTS-1u));
        if(!lp_sample(p,n,f,&w->re[i],&w->im[i])) return;
    }
    o->status=LP_COMPUTING; o->reasons=0u; w->finished=0u;
}
/* Four linear coefficients for each (tau, alpha): R0, L[uH], Rarc,
 * semi-infinite Warburg sigma. Two supports allow sigma=0 exactly. */
static int lp_solve(float a[4][5], unsigned n, float *x) {
    unsigned i,j,k,p; float v,t;
    for(i=0;i<n;i++) {
        p=i; for(j=i+1u;j<n;j++) if(fabsf(a[j][i])>fabsf(a[p][i])) p=j;
        if(fabsf(a[p][i])<1e-7f) return 0;
        if(p!=i) for(k=i;k<=n;k++) {t=a[i][k];a[i][k]=a[p][k];a[p][k]=t;}
        v=a[i][i]; for(k=i;k<=n;k++) a[i][k]/=v;
        for(j=0;j<n;j++) if(j!=i) {v=a[j][i];for(k=i;k<=n;k++) a[j][k]-=v*a[i][k];}
    }
    for(i=0;i<n;i++) x[i]=a[i][n]; return 1;
}
static void lp_candidate(LP_Work *w, float lt, float alpha) {
    float ar[LP_FIT_POINTS],ai[LP_FIT_POINTS],lf[LP_FIT_POINTS],wf[LP_FIT_POINTS];
    float matrix[4][5],x[4],br[4],bi[4],tau=powf(10.0f,lt),angle=alpha*LP_PI*.5f;
    unsigned i,j,k,dim; float err,power;
    for(i=0;i<LP_FIT_POINTS;i++) {
        float f=powf(10.0f,-1.0f+4.0f*(float)i/(float)(LP_FIT_POINTS-1u));
        float omega=2.0f*LP_PI*f,q=powf(omega*tau,alpha);
        float re=1.0f+q*cosf(angle),im=q*sinf(angle),den=re*re+im*im;
        ar[i]=re/den; ai[i]=-im/den; lf[i]=omega*.001f; wf[i]=1.0f/sqrtf(omega);
    }
    for(dim=3u;dim<=4u;dim++) {
        memset(matrix,0,sizeof(matrix)); memset(x,0,sizeof(x));
        for(i=0;i<LP_FIT_POINTS;i++) {
            br[0]=1.0f;br[1]=0.0f;br[2]=ar[i];br[3]=wf[i];
            bi[0]=0.0f;bi[1]=lf[i];bi[2]=ai[i];bi[3]=-wf[i];
            for(j=0;j<dim;j++) {
                for(k=0;k<dim;k++) matrix[j][k]+=br[j]*br[k]+bi[j]*bi[k];
                matrix[j][dim]+=br[j]*w->re[i]+bi[j]*w->im[i];
            }
        }
        if(!lp_solve(matrix,dim,x) || x[0]<=.01f || x[2]<=.01f || x[2]>=2000.0f || x[1]<-2.0f || x[1]>20.0f || x[3]<0.0f) continue;
        err=0.0f;power=0.0f;
        for(i=0;i<LP_FIT_POINTS;i++) {
            float er=x[0]+x[2]*ar[i]+x[3]*wf[i]-w->re[i];
            float ei=x[1]*lf[i]+x[2]*ai[i]-x[3]*wf[i]-w->im[i];
            err+=er*er+ei*ei; power+=w->re[i]*w->re[i]+w->im[i]*w->im[i];
        }
        err=100.0f*sqrtf(err/power);
        if(err<w->best_error) {w->best_error=err;w->best_r=x[2];w->best_logtau=lt;w->best_alpha=alpha;}
    }
}
uint8_t LP_Step(LP_Result *o, LP_Work *w) {
    unsigned budget=2u;
    if(w->finished) return 1u;
    while(budget--) {
        float lt,alpha;
        if(w->level==0u) {
            lt=-5.5f+.25f*(float)(w->candidate/8u);
            alpha=.35f+.1f*(float)(w->candidate%8u); if(alpha>1.0f) alpha=1.0f;
        } else {
            lt=w->center_tau+((float)(w->candidate/3u)-1.0f)*w->step_tau;
            alpha=w->center_alpha+((float)(w->candidate%3u)-1.0f)*w->step_alpha;
        }
        if(lt>=-5.5f && lt<=1.0f && alpha>=.35f && alpha<=1.0f) lp_candidate(w,lt,alpha);
        w->candidate++;
        if(w->candidate >= (w->level==0u?216u:9u)) {
            w->level++; w->candidate=0u;
            w->center_tau=w->best_logtau; w->center_alpha=w->best_alpha;
            w->step_tau=.125f/powf(2.0f,(float)(w->level-1u));
            w->step_alpha=.05f/powf(2.0f,(float)(w->level-1u));
            if(w->level>5u) {
                w->finished=1u; o->fit_error_pct=w->best_error;
                if(w->best_error<=3.0f && w->best_logtau>-5.49f && w->best_logtau<.99f && w->best_alpha>.351f) lp_put(o,LP_RARC,w->best_r);
                else o->reasons|=LP_REASON_FIT;
                if(w->best_error>10.0f) {o->status=LP_BAD_SPECTRUM;o->reasons|=LP_REASON_SPECTRUM;}
                return 1u;
            }
        }
    }
    return 0u;
}
void LP_Classify(const LP_Context *ctx, LP_Result *o) {
    unsigned c,k,j; const LP_BaselineCondition *b=0; float polar=-1e9f,shape=-1e9f;
    o->trigger_mask=0u;o->baseline_mask=0u;o->combined_score=0.0f;
    memset(o->baseline,0,sizeof(o->baseline));memset(o->score,0,sizeof(o->score));
    if(o->status==LP_BAD_SPECTRUM) return;
    o->reasons&=LP_REASON_FIT;
    o->reasons|=ctx->invalid_reasons;
    if(ctx->invalid_reasons) {o->status=LP_CONDITIONS;return;}
    if(!isfinite(ctx->temperature)||!isfinite(ctx->soc)||!isfinite(ctx->soh)) {o->status=LP_CONDITIONS;o->reasons|=LP_REASON_SOC|LP_REASON_SOH|LP_REASON_TEMP;return;}
    for(c=0;c<LP_BASELINE_CONDITION_COUNT;c++) {
        const LP_BaselineCondition *p=&lp_baseline[c];
        if(fabsf(ctx->temperature-p->temperature)<=2.0f && fabsf(ctx->soc-p->soc)<=3.0f) {b=p;break;}
    }
    if(!b || ctx->soh<b->soh_min || ctx->soh>b->soh_max) {o->status=LP_RANGE;o->reasons|=LP_REASON_RANGE;return;}
    for(k=0;k<LP_FEATURE_COUNT;k++) {
        const LP_BaselineFeature *f=&b->feature[k]; float expected=0.0f,score; int found=0;
        if(!(o->valid_mask&(1u<<k)) || f->count<2u || f->threshold<=0.0f) continue;
        for(j=1u;j<f->count;j++) if(ctx->soh>=f->soh[j-1u] && ctx->soh<=f->soh[j]) {
            float t=(ctx->soh-f->soh[j-1u])/(f->soh[j]-f->soh[j-1u]);
            expected=f->value[j-1u]+t*(f->value[j]-f->value[j-1u]);found=1;break;
        }
        if(!found) continue;
        score=(o->value[k]-expected)/f->threshold;
        score=lp_direction[k]==0?fabsf(score):score*(float)lp_direction[k];
        o->baseline[k]=expected;o->score[k]=score;o->baseline_mask|=(uint16_t)(1u<<k);
        if(score>1.0f) o->trigger_mask|=(uint16_t)(1u<<k);
        if(k==LP_SPAN1 || k==LP_POL01 || k==LP_RARC) polar=lp_max(polar,score);
        if(k==LP_PHASE1 || k==LP_PHASE10 || k==LP_PHASE100 || k==LP_LF_SLOPE || k==LP_ARC_PEAK) shape=lp_max(shape,score);
    }
    if(polar<-1e8f || shape<-1e8f) {o->status=LP_BAD_SPECTRUM;o->reasons|=LP_REASON_INCOMPLETE;return;}
    o->combined_score=lp_min(polar,shape);
    o->status=o->combined_score>1.0f?LP_SUSPECT:LP_NO_DEVIATION;
}
