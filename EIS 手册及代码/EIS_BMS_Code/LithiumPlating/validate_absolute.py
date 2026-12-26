"""Replay original spectra through model 0x0303, without a prior measurement.

Normal Flash data is never regenerated or augmented from validation samples.
Outputs go to results_threefreq; historical paired reports are left intact.
"""
import csv
import ctypes as ct
import hashlib
import json
from collections import Counter, defaultdict
from pathlib import Path
import tempfile

from native_build import build, SSP
from validate_multifrequency import History, bind, record, run, STATUS
from generate_multifrequency_reference import FEATURES

ROOT = Path(__file__).resolve().parent
OUT = ROOT / 'results_threefreq'


def save_csv(name, rows):
    if not rows:
        return
    with (OUT / name).open('w', encoding='utf-8-sig', newline='') as stream:
        writer = csv.DictWriter(stream, fieldnames=list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)


def main():
    OUT.mkdir(exist_ok=True)
    source = ROOT / 'results_fourfreq/sustech_validation_input.json'
    samples = json.loads(source.read_text('utf-8'))
    groups = defaultdict(list)
    seen = set()
    for s in samples:
        if s['stage'] != 'followup':
            continue
        key = (s['cell'], s['soh'], s['T'], s['soc'])
        signature = (key, s['numeric_signature'])
        if signature not in seen:
            seen.add(signature)
            groups[key].append(s)
    states, details, excluded = [], [], []
    with tempfile.TemporaryDirectory(prefix='lp_absolute_') as temp:
        lib = bind(ct.CDLL(str(build(temp))))
        try:
            for (cell, soh, temperature, soc), spectra in sorted(groups.items()):
                history = History()
                for token, spectrum in enumerate(spectra, 1):
                    result, work = run(lib, spectrum, history, 0, token)
                state = {k: v for k, v in record(cell, soh, result).items() if "1000" not in k}
                state["grade"] = int(result.score) if result.status in (3, 4, 10) else None
                state.update(T=temperature, SOC=soc, spectra=len(spectra),
                             source=' | '.join(s['path'] for s in spectra))
                states.append(state)
                if result.status not in (3, 4, 10):
                    continue
                for k, feature in enumerate(FEATURES):
                    if k in (3, 7):
                        continue
                    lower = result.lower[k] - work.noise[k]
                    upper = result.upper[k] + work.noise[k]
                    tag = 'low' if result.value[k] < lower else 'high' if result.value[k] > upper else 'inside'
                    # Compare against independently constructed interval bounds.
                    assert bool(result.feature_mask & (1 << k)) == (tag != 'inside'), (cell, soh, feature)
                    details.append(dict(cell=cell, soh=soh, feature=feature,
                        measured_mohm=result.value[k], center_mohm=result.normal[k],
                        lower_limit_mohm=lower, upper_limit_mohm=upper,
                        noise_mohm=work.noise[k], residual_mohm=result.residual[k],
                        tolerance_mohm=result.tolerance[k], deviation_pct=result.deviation_pct[k],
                        threshold_pct=result.threshold_pct[k], direction=tag))
            for spectrum in samples:
                if spectrum.get('soh') is None:
                    result, _ = run(lib, spectrum)
                    assert result.status == 5 and result.reasons & 4
                    excluded.append(dict(cell=spectrum['cell'], status=STATUS[result.status],
                                         reasons=result.reasons, source=spectrum['path']))
        finally:
            import _ctypes
            _ctypes.FreeLibrary(lib._handle)
            del lib
    counts = Counter(s['status'] for s in states)
    assert counts == {'suspected': 18, 'no_deviation': 1, 'range': 1}, counts
    assert len(details) == 114
    summary = dict(model_version='0x0303', comparison='1/10/100 Hz absolute deviations; grade=abnormal frequency count',
        source_sha256=hashlib.sha256(source.read_bytes()).hexdigest(),
        algorithm_sha256=hashlib.sha256((SSP/'SSP_PLATING_Z1.c').read_bytes()).hexdigest(),
        followup_states=len(states), status_counts=dict(counts),
        checked_features=len(details), unknown_soh_excluded=len(excluded),
        suspected_cells=sorted({s['cell'] for s in states if s['status']=='suspected'}),
        note='Replay checks algorithm consistency, not diagnostic performance or confirmed metallic lithium. '
             'Temperature and SOC in validation inputs include experimental assumptions.')
    save_csv('absolute_states.csv', states)
    save_csv('absolute_feature_bounds.csv', details)
    save_csv('unknown_soh_excluded.csv', excluded)
    (OUT/'validation_summary.json').write_text(json.dumps(summary, ensure_ascii=False, indent=2), 'utf-8')
    print(json.dumps(summary, ensure_ascii=False, indent=2))


if __name__ == '__main__':
    main()
