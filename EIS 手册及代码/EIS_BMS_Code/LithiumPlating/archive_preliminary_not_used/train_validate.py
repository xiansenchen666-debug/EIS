"""Build SYSU-only baseline, freeze it, then evaluate SUSTECH holdout data.

Run: python train_validate.py [--refresh]
Reference snapshot retains original relative paths and all 415 spectra.
"""
import argparse
import csv
import hashlib
import html
import json
import math
from pathlib import Path
from statistics import mean, median
import numpy as np
from lithium_plating import FEATURES, VERSION, Detector, extract_features, finite, interpolate

ROOT = Path(__file__).resolve().parent
OUT = ROOT/'results'


def save(name, obj):
    (OUT/name).write_text(json.dumps(obj, ensure_ascii=False, indent=2, allow_nan=False), encoding='utf-8')


def write_csv(name, rows):
    if not rows:
        return
    keys = list(dict.fromkeys(k for r in rows for k in r))
    with (OUT/name).open('w', newline='', encoding='utf-8-sig') as f:
        w = csv.DictWriter(f, fieldnames=keys); w.writeheader(); w.writerows(rows)


def clean(obj):
    if isinstance(obj, dict): return {k: clean(v) for k, v in obj.items()}
    if isinstance(obj, list): return [clean(v) for v in obj]
    if isinstance(obj, float) and not math.isfinite(obj): return None
    return obj


def group_means(rows):
    groups = {}
    for r in rows:
        key = (r['T'], r['soc'], r['soh'], r['cell'])
        groups.setdefault(key, []).append(r)
    output = []
    for (t, soc, soh, cell), rs in groups.items():
        out = dict(T=t, soc=soc, soh=soh, cell=cell, repeats=len(rs))
        for key in FEATURES:
            vals = [r['features'].get(key) for r in rs if finite(r['features'].get(key))]
            out[key] = mean(vals) if vals else None
        output.append(out)
    return output


def build_model(cells):
    conditions = []; loo_rows = []
    for t, soc in sorted({(r['T'], r['soc']) for r in cells}):
        group = [r for r in cells if r['T']==t and r['soc']==soc]
        levels = sorted({r['soh'] for r in group})
        condition = dict(temperature=t, soc=soc, soh_min=min(levels), soh_max=max(levels), features={})
        for key, (_, _, direction, _) in FEATURES.items():
            knots = []; residuals = []
            for soh in levels:
                rs = [r for r in group if r['soh']==soh and finite(r.get(key))]
                if len(rs) < 2: continue
                knots.append([soh, median(r[key] for r in rs), len(rs)])
                for r in rs:
                    expected = median(v[key] for v in rs if v['cell']!=r['cell'])
                    resid = r[key]-expected
                    residuals.append(direction*resid)
                    loo_rows.append(dict(T=t, soc=soc, soh=soh, cell=r['cell'], feature=key, value=r[key], expected=expected, directed_residual=direction*resid))
            if len(knots) < 2 or len(residuals) < 4: continue
            # Normal data only. Floor guards small cell groups/quantization.
            floor = max(.05*median(abs(k[1]) for k in knots), .02 if key!='LF_slope' else .05)
            threshold = max(float(np.quantile(residuals, .95)), floor)
            condition['features'][key] = {'knots': knots, 'threshold': threshold, 'calibration_cells': len(residuals), 'threshold_method': 'max(normal-cell LOOCV directed residual q95, 5% baseline magnitude, numerical floor)'}
        conditions.append(condition)
    model = {'version': VERSION, 'model_id': 'SYSU-aging-20261014-v01', 'scope': '同体系同生产批次中大电芯；实测温度/SOC匹配、静置后完整EIS；筛查用途',
             'training_cells': len({r['cell'] for r in cells}), 'conditions': conditions,
             'decision': 'min(max(polarization scores), max(shape scores)) > 1',
             'limitations': ['小样本留一阈值不是独立验证的特异度', '深理工低温造样标签不是独立析锂真值', '跨仪器偏差与温度/静置差异尚未量化']}
    return model, loo_rows


def average_features(rows):
    return {key: mean(v) if (v := [r['features'].get(key) for r in rows if finite(r['features'].get(key))]) else None for key in FEATURES}


def table(rows):
    if not rows: return '<p>无数据</p>'
    keys = list(rows[0])
    def fmt(v): return f'{v:.3f}' if isinstance(v, float) else str(v)
    return '<table><tr>'+''.join('<th>'+html.escape(k)+'</th>' for k in keys)+'</tr>'+''.join('<tr>'+''.join('<td>'+html.escape(fmt(r.get(k,'')))+'</td>' for k in keys)+'</tr>' for r in rows)+'</table>'


def main():
    ap = argparse.ArgumentParser(); ap.add_argument('--refresh', action='store_true'); args = ap.parse_args()
    OUT.mkdir(exist_ok=True)
    source = ROOT/'data/spectra_reference.json'
    digest = hashlib.sha256(source.read_bytes()+(ROOT/'lithium_plating.py').read_bytes()).hexdigest()
    cache = OUT/'feature_cache.json'
    old = json.loads(cache.read_text(encoding='utf-8')) if cache.exists() else {}
    if not args.refresh and old.get('digest')==digest:
        rows = old['rows']
    else:
        rows = []
        for i, s in enumerate(json.loads(source.read_text(encoding='utf-8'))):
            r = clean({k:v for k,v in s.items() if k!='points'})
            try: r.update(extract_features(s['points']))
            except (ValueError, TypeError, OverflowError) as exc: r.update(features={}, excluded=str(exc))
            rows.append(r)
            if i%30==0: print(f'Features {i}/415', flush=True)
        save('feature_cache.json', {'digest': digest, 'rows': rows})
    baseline = [r for r in rows if r['site']=='SYSU' and finite(r['soh']) and r['features']]
    # Only labeled A/B/C/D/E cohort cells, not earlier Spare board experiments.
    cells = group_means(baseline)
    model, loo = build_model(cells)
    model['reference_sha256'] = hashlib.sha256(source.read_bytes()).hexdigest()
    (ROOT/'baseline.json').write_text(json.dumps(model, ensure_ascii=False, indent=2, allow_nan=False), encoding='utf-8')
    detector = Detector(); write_csv('normal_cell_means.csv', cells)
    for r in loo:
        c = detector.condition(r['T'], r['soc'], r['soh'])
        cfg = c['features'].get(r['feature'])
        r['score'] = r['directed_residual']/cfg['threshold'] if cfg else None
    write_csv('normal_leave_one_cell_out.csv', loo)
    # Freeze above before looking at SUSTECH outcomes. No threshold optimization.
    follow = [r for r in rows if r['site']=='SUSTECH' and r['stage']=='followup']
    validations = []; detail = []
    for r in follow:
        soh = r['soh'] if finite(r['soh']) else (100 if r['cell']=='47761' else None)
        try:
            score = detector.score_features(r['features'], 25, 50, soh) if r['features'] else {'status':'insufficient','label':r.get('excluded','不可用')}
        except ValueError as exc: score = {'status':'out_of_domain','label':str(exc)}
        item = dict(cell=r['cell'], soh=soh, status=score['status'], score=score.get('score'), Rarc=r.get('fit',{}).get('Rarc'), Rarc_valid=r.get('fit',{}).get('valid',False), path=r['path'], conditions='25C/50SOC为分析假设，实测温度未记录')
        validations.append(item); detail.append({**item, 'result':score})
    write_csv('validation_followup.csv', validations); save('validation_details.json', detail)
    normals = [r for r in loo if r['T']==25 and r['soc']==50 and finite(r.get('score'))]
    positive = [d for d in detail if d['cell']!='47761' and d['status'] not in ('out_of_domain','insufficient')]
    ranking = []
    for key, (label, _, _, family) in FEATURES.items():
        ns = [r['score'] for r in normals if r['feature']==key]
        ps = [d['result']['metrics'][key]['score'] for d in positive if key in d['result']['metrics']]
        if not ns or not ps: continue
        auc = mean(float(p>n)+.5*float(p==n) for p in ps for n in ns)
        pcells = {d['cell'] for d in positive if key in d['result']['metrics']}
        hitcells = {d['cell'] for d in positive if d['result']['metrics'].get(key,{}).get('hit')}
        ranking.append(dict(feature=key, label=label, family=family, states=len(ps), hit_states=sum(p>1 for p in ps), cells=len(pcells), hit_cells=len(hitcells), normal_loo_hits=sum(n>1 for n in ns), normal_loo_n=len(ns), exploratory_auc=auc))
    ranking.sort(key=lambda r:(-r['hit_states']/r['states'], -r['exploratory_auc']))
    write_csv('feature_ranking.csv', ranking)
    caps = {r['cell']:float(r['retention']) for r in csv.DictReader((ROOT/'data/paired_capacity.csv').open(encoding='utf-8-sig'))}
    june = [r for r in rows if r['site']=='SUSTECH' and r['batch']=='测试数据3' and r['stage'] in ('before','after')]
    paired = []; paired_metrics = []
    for cell in sorted({r['cell'] for r in june}):
        stages = {st:[r for r in june if r['cell']==cell and r['stage']==st] for st in ('before','after')}
        b, a = [average_features(stages[st]) for st in ('before','after')]
        fitvalid = all(r.get('fit',{}).get('valid') for rs in stages.values() for r in rs) and all(len(rs)==3 for rs in stages.values())
        ret = caps[cell]
        pair = dict(cell=cell, capacity_retention=ret, before_Rarc=b['Rarc'], after_Rarc=a['Rarc'], Rarc_change_pct=(a['Rarc']/b['Rarc']-1)*100 if finite(a['Rarc']) and finite(b['Rarc']) else None, strict_pair_usable=fitvalid, note='回温/静置仍有混杂；三次复测不视为独立电芯' if fitvalid else '前测频谱质量不足，不能判断前后变化')
        if ret>100: pair['note']+='；容量>100%，配对基线仅以100%截断作敏感性参考'
        paired.append(pair)
        if fitvalid:
            for key, val in detector.compare(b,a,temperature=25,soc=50,soh_before=100,soh_after=min(100,ret)).items():
                paired_metrics.append(dict(cell=cell,feature=key,**val))
    write_csv('validation_paired.csv', paired); write_csv('paired_residuals.csv', paired_metrics)
    exclusions = [{k:r.get(k) for k in ('site','batch','cell','path','excluded')} for r in rows if not r['features']]
    write_csv('spectrum_exclusions.csv', exclusions)
    percell = []
    for cell in sorted({r['cell'] for r in validations}):
        rs = [r for r in validations if r['cell']==cell]
        percell.append(dict(cell=cell, SOH='/'.join(f"{r['soh']:g}" for r in rs), hits=sum(r['status']=='suspected' for r in rs), evaluated=sum(r['status'] not in ('out_of_domain','insufficient') for r in rs), excluded=sum(r['status'] in ('out_of_domain','insufficient') for r in rs)))
    write_csv('validation_cells.csv', percell)
    summary = dict(training_spectra=len(baseline),training_cells=model['training_cells'], conditions=len(model['conditions']), followup_aged_states=len(positive),followup_aged_hits=sum(d['status']=='suspected' for d in positive), normal_bol_flags=sum(d['status']=='suspected' for d in detail if d['cell']=='47761'),followup_hit_cells=len({d['cell'] for d in positive if d['status']=='suspected'}), normal_loo_warning='LOO用于阈值校准，不能作为独立特异度；没有跨校正常老化阴性验证集。')
    save('summary.json', summary)
    report = '''<!doctype html><meta charset="utf-8"><title>析锂算法验证</title><style>body{font:15px/1.7 "Microsoft YaHei",sans-serif;margin:40px auto;max-width:1350px;padding:24px;color:#19303f}h1,h2{color:#125a70}table{border-collapse:collapse;width:100%;font-size:13px;margin:20px 0}th,td{padding:9px;border:1px solid #d7e3e8;text-align:left}th{background:#eaf3f5}.note{background:#fff6df;padding:18px}code{background:#eef3f5}</style><h1>正常老化基线 → 析锂相关偏离筛查 v0.1</h1>'''
    report += '<p>基线：中山大学同批次电芯，先平均同一电芯的复测，再取各 SOH 电芯中位数；SOH 分段线性插值。按温度/SOC 分组，禁止 SOH 外推。阈值只用中大留一电芯残差，固定后才评估深理工。</p>'
    report += '<div class="note">结果为低温造样的探索性识别，不是独立证实析锂的准确率。深理工实测温度未记录、SOC按流程/电压近似匹配；仪器、温度和静置过程仍有混杂。上位机须确认条件才能判断；不控制保护或 MOS。Rarc 是全电芯单弧等效阻抗，拟合失败时不用于识别。</div>'
    report += '<h2>结果概览</h2>'+table([summary])+'<h2>指标比较</h2><p>按冻结阈值的低温造样检出比例排序；AUC 为当前样本的描述性区分度，不能用来宣称泛化性能。相互相关的指标不代表独立证据。</p>'+table(ranking)
    report += '<h2>逐电芯低温循环跟踪</h2>'+table(percell)+'<h2>六月前后配对</h2>'+table(paired)
    report += '<h2>使用</h2><p>上位机“析锂识别”页，完整扫频后输入实际温度、SOC、SOH，确认电芯体系和测量稳定条件，点击识别。建议 0.1–1000 Hz 以上完整频段。可导出 JSON 追溯每个指标实测值、基线和残差。当前条件按整包统一填写，电芯 SOH/温度差异明显时须单独测量分析。</p><h2>复现</h2><p><code>python train_validate.py --refresh</code>。data/spectra_reference.json 保留 415 条频谱和原始路径；results 下包含排除清单、正常电芯均值、留一校准、逐频谱和逐电芯结果。测试数据1/2存在SOC/电压等不匹配，不纳入严格效果统计。</p>'
    (OUT/'validation_report.html').write_text(report,encoding='utf-8')
    print(json.dumps(summary, ensure_ascii=False, indent=2), flush=True)


if __name__=='__main__': main()
