"""Generate Flash baseline and validate the actual float32 MCU implementation.

No SUSTECH data enter baseline or threshold calibration. No host inference in
the upper computer. Requires Python/numpy and MSVC only for offline replay.
"""
import ctypes as ct
import csv
import hashlib
import html
import json
import math
from pathlib import Path
from statistics import mean, median
import tempfile
import numpy as np
from native_build import build, SSP

ROOT=Path(__file__).resolve().parent
OUT=ROOT/'results_mcu'
N=11
KEYS=['Rarc','span_1_1000','P_0.1Hz','phase_1Hz','phase_10Hz','phase_100Hz','LF_slope','arc_peak','minusIm_0.1Hz','R0_cross','span_10_1000']
LABELS=['Rct相关弧阻 Rarc','1–1000 Hz极化跨度','0.1 Hz总极化','1 Hz相位','10 Hz相位','100 Hz相位','低频斜率','中频弧峰高','0.1 Hz负虚部','R0','10–1000 Hz极化跨度']
DIRECTIONS=[-1,-1,-1,0,0,0,1,-1,-1,-1,-1]
STATUS=['empty','collecting','computing','no_deviation','suspected','conditions','out_of_range','bad_spectrum','aborted']

class Point(ct.Structure): _fields_=[('hz',ct.c_float),('real',ct.c_float),('imag',ct.c_float)]
class Context(ct.Structure): _fields_=[('temperature',ct.c_float),('soc',ct.c_float),('soh',ct.c_float),('invalid_reasons',ct.c_uint16)]
class Result(ct.Structure):
    _fields_=[('value',ct.c_float*N),('baseline',ct.c_float*N),('score',ct.c_float*N),('combined_score',ct.c_float),('fit_error_pct',ct.c_float),('valid_mask',ct.c_uint16),('baseline_mask',ct.c_uint16),('trigger_mask',ct.c_uint16),('reasons',ct.c_uint16),('status',ct.c_uint8),('point_count',ct.c_uint8)]
class Work(ct.Structure):
    _fields_=[('re',ct.c_float*25),('im',ct.c_float*25)]+[(k,ct.c_float) for k in ['best_error','best_r','best_logtau','best_alpha','center_tau','center_alpha','step_tau','step_alpha']]+[('candidate',ct.c_uint16),('level',ct.c_uint8),('finished',ct.c_uint8)]

def library(folder):
    lib=ct.CDLL(str(build(folder)))
    lib.LP_Begin.argtypes=[ct.POINTER(Point),ct.c_uint16,ct.POINTER(Result),ct.POINTER(Work)]
    lib.LP_Step.argtypes=[ct.POINTER(Result),ct.POINTER(Work)];lib.LP_Step.restype=ct.c_uint8
    lib.LP_Classify.argtypes=[ct.POINTER(Context),ct.POINTER(Result)]
    return lib

def replay(lib,s,soh=None,flags=0):
    pts=(Point*len(s['points']))(*(Point(*p[:3]) for p in s['points']))
    r=Result(); w=Work();lib.LP_Begin(pts,len(pts),ct.byref(r),ct.byref(w))
    steps=0
    while not lib.LP_Step(ct.byref(r),ct.byref(w)):
        steps+=1
        if steps>150: raise AssertionError('Unbounded fit')
    context=Context(s['T'],s['soc'] if s['soc'] is not None else 50,soh if soh is not None else s['soh'] if s['soh'] is not None else 100,flags)
    lib.LP_Classify(ct.byref(context),ct.byref(r))
    return r

def safe(v):
    if isinstance(v,dict):return {k:safe(x) for k,x in v.items()}
    if isinstance(v,list):return [safe(x) for x in v]
    if isinstance(v,float) and not math.isfinite(v):return None
    return v

def jsave(path,v): path.write_text(json.dumps(safe(v),ensure_ascii=False,indent=2,allow_nan=False),encoding='utf8')
def csvsave(name,rows):
    if not rows:return
    keys=list(dict.fromkeys(k for r in rows for k in r))
    with (OUT/name).open('w',encoding='utf-8-sig',newline='') as f:
        w=csv.DictWriter(f,fieldnames=keys);w.writeheader();w.writerows(rows)
def finite(v):return v is not None and math.isfinite(v)

def make_model(rows):
    groups={}
    for r in rows:
        if r['site']=='SYSU' and finite(r['soh']) and r['valid_mask'] and r['status']!='bad_spectrum':
            groups.setdefault((r['T'],r['soc'],r['soh'],r['cell']),[]).append(r)
    cells=[]
    for (t,soc,soh,cell),rs in groups.items():
        v=dict(T=t,soc=soc,soh=soh,cell=cell,repeats=len(rs))
        for key in KEYS:
            vals=[r[key] for r in rs if finite(r[key])];v[key]=mean(vals) if vals else None
        cells.append(v)
    conditions=[];loo=[]
    for t,soc in sorted({(r['T'],r['soc']) for r in cells}):
        group=[r for r in cells if r['T']==t and r['soc']==soc];levels=sorted({r['soh'] for r in group})
        c=dict(temperature=t,soc=soc,soh_min=min(levels),soh_max=max(levels),features={})
        for k,key in enumerate(KEYS):
            knots=[];cal=[]
            for soh in levels:
                rs=[r for r in group if r['soh']==soh and finite(r[key])]
                if len(rs)<2:continue
                knots.append([soh,median(r[key] for r in rs),len(rs)])
                for r in rs:
                    ex=median(v[key] for v in rs if v['cell']!=r['cell'])
                    d=r[key]-ex;directed=d*DIRECTIONS[k] if DIRECTIONS[k] else abs(d)
                    cal.append(directed);loo.append(dict(T=t,soc=soc,soh=soh,cell=r['cell'],feature=key,directed_residual=directed))
            if len(knots)<2 or len(cal)<4:continue
            floor=max(.05*median(abs(v[1]) for v in knots),.05 if key=='LF_slope' else .02)
            c['features'][key]={'knots':knots,'threshold':max(float(np.quantile(cal,.95)),floor)}
        conditions.append(c)
    for r in loo:
        c=next(c for c in conditions if c['temperature']==r['T'] and c['soc']==r['soc'])
        r['score']=r['directed_residual']/c['features'][r['feature']]['threshold'] if r['feature'] in c['features'] else None
    return conditions,cells,loo

def write_header(conditions,digest):
    def f(v):return format(v,'.9g')+('f' if '.' in format(v,'.9g') or 'e' in format(v,'.9g') else '.0f')
    text='/* Generated from SYSU only. SHA256: '+digest+'\n * const objects are linked into Flash; no runtime table copy or heap. */\n#ifndef SSP_LITHIUM_PLATING_BASELINE_H\n#define SSP_LITHIUM_PLATING_BASELINE_H\n'
    text+='typedef struct { float threshold; unsigned char count; float soh[5],value[5]; } LP_BaselineFeature;\n'
    text+='typedef struct { float temperature,soc,soh_min,soh_max; LP_BaselineFeature feature[LP_FEATURE_COUNT]; } LP_BaselineCondition;\n'
    text+=f'#define LP_BASELINE_CONDITION_COUNT {len(conditions)}u\nstatic const signed char lp_direction[LP_FEATURE_COUNT]={{'+','.join(map(str,DIRECTIONS))+'};\n'
    text+='static const LP_BaselineCondition lp_baseline[LP_BASELINE_CONDITION_COUNT]={\n'
    for c in conditions:
        text+='{'+','.join(f(c[k]) for k in ['temperature','soc','soh_min','soh_max'])+',{\n'
        for key in KEYS:
            v=c['features'].get(key)
            if v:
                text+='{'+f(v['threshold'])+','+str(len(v['knots']))+'u,{'+','.join(f(x[0]) for x in v['knots'])+'},{'+','.join(f(x[1]) for x in v['knots'])+'}}, /* '+key+' */\n'
            else:text+='{0.0f,0u,{0.0f},{0.0f}},\n'
        text+='}},\n'
    text+='};\n#endif\n';(SSP/'SSP_LITHIUM_PLATING_BASELINE.h').write_text(text,encoding='utf8')

def result_row(s,r):
    out={k:v for k,v in s.items() if k not in ('points','duplicate_of')}
    out.update(status=STATUS[r.status],valid_mask=r.valid_mask,baseline_mask=r.baseline_mask,trigger_mask=r.trigger_mask,reasons=r.reasons,combined_score=r.combined_score,fit_error_pct=r.fit_error_pct)
    for k,key in enumerate(KEYS):
        out[key]=float(r.value[k]) if r.valid_mask&(1<<k) else None
        out[key+'_baseline']=float(r.baseline[k]) if r.baseline_mask&(1<<k) else None
        out[key+'_score']=float(r.score[k]) if r.baseline_mask&(1<<k) else None
    return out

def main():
    OUT.mkdir(exist_ok=True)
    normal_source=ROOT/'data/sysu_spectra.json'
    validation_source=ROOT.parents[1]/'tools/plating_validation_data/sustech_spectra.json'
    spectra=safe(json.loads(normal_source.read_text(encoding='utf8'))+json.loads(validation_source.read_text(encoding='utf8')))
    rawhash=hashlib.sha256(normal_source.read_bytes()).hexdigest()
    with tempfile.TemporaryDirectory(prefix='lp_extract_') as tmp:
        lib=library(tmp);rows=[]
        for i,s in enumerate(spectra):
            rows.append(result_row(s,replay(lib,s)))
            if i%100==0:print('C feature replay',i,flush=True)
        # Release native library before the temporary-directory cleanup.
        import _ctypes
        _ctypes.FreeLibrary(lib._handle);del lib
    conditions,cells,loo=make_model(rows)
    write_header(conditions,rawhash)
    jsave(OUT/'baseline.json',{'conditions':conditions,'source_sha256':rawhash,'threshold':'SYSU-only q95 cell leave-one-out, numerical floor'})
    csvsave('normal_cell_means.csv',cells);csvsave('normal_leave_one_cell_out.csv',loo)
    # Recompile with the frozen Flash table; evaluate with the actual C scorer.
    with tempfile.TemporaryDirectory(prefix='lp_validate_') as tmp:
        lib=library(tmp)
        allrows=[result_row(s,replay(lib,s)) for s in spectra]
        _ctypes.FreeLibrary(lib._handle);del lib
    csvsave('all_spectra.csv',allrows)
    follow=[r for r in allrows if r['stage']=='followup']
    positives=[r for r in follow if r['cell']!='47761' and r['status'] in ('suspected','no_deviation')]
    ranking=[]
    for key,label in zip(KEYS,LABELS):
        ns=[r['score'] for r in loo if r['T']==25 and r['soc']==50 and r['feature']==key and finite(r['score'])]
        ps=[r[key+'_score'] for r in positives if finite(r[key+'_score'])]
        ranking.append(dict(feature=key,label=label,available_states=len(ps),hit_states=sum(x>1 for x in ps),normal_calibration_flags=sum(x>1 for x in ns),normal_cells=len(ns),exploratory_auc=mean(float(p>n)+.5*float(p==n) for p in ps for n in ns) if ps and ns else None))
    ranking.sort(key=lambda r:(-r['hit_states']/max(1,r['available_states']),-(r['exploratory_auc'] or 0)))
    csvsave('feature_ranking.csv',ranking);csvsave('validation_followup.csv',follow)
    percell=[]
    for cell in sorted({r['cell'] for r in follow}):
        rs=[r for r in follow if r['cell']==cell]
        percell.append(dict(cell=cell,soh='/'.join(str(r['soh']) for r in rs),hits=sum(r['status']=='suspected' for r in rs),evaluated=sum(r['status'] in ('suspected','no_deviation') for r in rs),outside=sum(r['status']=='out_of_range' for r in rs)))
    csvsave('validation_cells.csv',percell)
    loo_combined=[]
    for cell in sorted({r['cell'] for r in loo if r['T']==25 and r['soc']==50}):
        rs={r['feature']:r['score'] for r in loo if r['T']==25 and r['soc']==50 and r['cell']==cell and finite(r['score'])}
        p=max((rs[k] for k in ['Rarc','span_1_1000','P_0.1Hz'] if k in rs),default=-1e9)
        s=max((rs[k] for k in ['phase_1Hz','phase_10Hz','phase_100Hz','LF_slope','arc_peak'] if k in rs),default=-1e9)
        loo_combined.append(dict(cell=cell,score=min(p,s),flag=min(p,s)>1))
    csvsave('normal_combined_calibration.csv',loo_combined)
    caps={r['cell']:float(r['retention']) for r in csv.DictReader((ROOT/'data/paired_capacity.csv').open(encoding='utf-8-sig'))}
    pairs=[]
    for cell,cap in caps.items():
        rs=[r for r in allrows if r['batch']=='测试数据3' and r['cell']==cell and r['stage'] in ('before','after')]
        stages={stage:[r for r in rs if r['stage']==stage] for stage in ('before','after')}
        for key in KEYS:
            vals={stage:[r[key] for r in group if finite(r[key])] for stage,group in stages.items()}
            b,a=vals['before'],vals['after']
            pairs.append(dict(cell=cell,feature=key,before=mean(b) if len(b)==3 else None,after=mean(a) if len(a)==3 else None,change=mean(a)-mean(b) if len(a)==len(b)==3 else None,change_pct=(mean(a)/mean(b)-1)*100 if len(a)==len(b)==3 and abs(mean(b))>1e-6 else None,capacity_retention=cap,usable=len(a)==len(b)==3))
    csvsave('validation_paired.csv',pairs)
    summary=dict(training_spectra=sum(r['site']=='SYSU' and finite(r['soh']) for r in rows),training_cells=len({r['cell'] for r in cells}),conditions=len(conditions),followup_aged_states=len(positives),followup_aged_hits=sum(r['status']=='suspected' for r in positives),identified_cells=[r['cell'] for r in percell if r['cell']!='47761' and r['hits']],bol_control_states=sum(r['cell']=='47761' and r['status'] in ('suspected','no_deviation') for r in follow),bol_control_hits=sum(r['cell']=='47761' and r['status']=='suspected' for r in follow),firmware_feature_count=N,workspace_bytes=ct.sizeof(Work),per_cell_result_bytes=ct.sizeof(Result))
    jsave(OUT/'summary.json',summary)
    summary['normal_combined_calibration_flags']=sum(r['flag'] for r in loo_combined)
    summary['normal_combined_calibration_n']=len(loo_combined)
    jsave(OUT/'summary.json',summary)
    def table(rs):
        if not rs:return ''
        keys=list(rs[0]);fmt=lambda v:f'{v:.3f}' if isinstance(v,float) else str(v)
        return '<table><tr>'+''.join('<th>'+html.escape(k)+'</th>' for k in keys)+'</tr>'+''.join('<tr>'+''.join('<td>'+html.escape(fmt(r.get(k)))+'</td>' for k in keys)+'</tr>' for r in rs)+'</table>'
    report='<!doctype html><meta charset="utf-8"><title>MCU析锂算法验证</title><style>body{font:15px/1.7 Microsoft YaHei,sans-serif;max-width:1400px;margin:40px auto;padding:24px;color:#203744}h1,h2{color:#146174}table{border-collapse:collapse;width:100%;font-size:12px}th,td{border:1px solid #d3dfe5;padding:8px;text-align:left}th{background:#eaf3f6}.note{padding:16px;background:#fff5df}</style><h1>MCU 多指标析锂相关偏离算法</h1>'
    report+='<p>计算全部在 C 固件中执行。基线 const 表驻留 Flash，按温度/SOC 选择分组，按 SOH 插值；上位机只传输原始频谱、读取结果。输入只使用 0.04–3500 Hz，单弧拟合使用 0.1–1000 Hz；低于0.1 Hz的邻点仅用于插值。C 代码在电脑上编译回放，与 MCU 共用同一源文件和基线。</p>'
    report+='<div class="note">这是低温造样样本的探索性识别，不是已知析锂真值上的灵敏度。深理工实测温度未记录，分析假定25°C/50% SOC；未用其数据调阈值。跨仪器正常老化阴性组缺失，不能据此宣称泛化准确率。Rarc 是全电芯等效弧阻；拟合误差&gt;3%或参数到边界时不参加识别。</div>'
    report+='<h2>摘要</h2>'+table([summary])+'<h2>指标比较</h2><p>相位按偏离绝对值，低频斜率按升高，其余按降低评价；各指标阈值为中大正常电芯留一残差95%分位与数值下限的较大值。极化类至少一项、形状类至少一项同时超过阈值才提示疑似。留一数据用于校准，不能另称独立特异度。</p>'+table(ranking)
    report+='<h2>逐电芯结果</h2>'+table(percell)+'<h2>六月配对 Rct 相关结果</h2>'+table([r for r in pairs if r['feature']=='Rarc'])
    report+='<p>25°C、50% SOC 的正常老化组，老化后的单弧拟合不够可靠，无法建立合格的 Rarc 老化曲线。因此本组识别由其他有效指标完成，Rarc 可显示及用于前后配对分析，但不参与该条件的老化基线判断。不能将这些结果说成“已验证Rct检测准确率”。</p>'
    report+='<p>48421 的前测不满足可靠拟合要求，不能判断配对 Rarc 下降。复测三次不当作三颗独立电芯；复测期间仍有变化，温度和静置时间仍需控制。容量超过100%的样本不对老化基线外推。</p><h2>文件</h2><p>all_spectra.csv保留全部415条频谱结果与原始路径；validation_followup.csv给出各指标、基线、分数；validation_paired.csv给出前后指标变化；normal_leave_one_cell_out.csv为正常校准残差。测试数据1/2因SOC/电压不匹配，不纳入严格效果统计。</p>'
    (OUT/'validation_report.html').write_text(report,encoding='utf8')
    print(json.dumps(summary,ensure_ascii=False,indent=2),flush=True)

if __name__=='__main__':main()
