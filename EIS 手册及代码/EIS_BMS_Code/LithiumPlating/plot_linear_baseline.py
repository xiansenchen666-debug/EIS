"""Export piecewise-linear baseline curves using the exact MCU C algorithm."""
import csv
import ctypes as ct
import json
from pathlib import Path
import tempfile

import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt

from native_build import build
from validate_multifrequency import bind

ROOT = Path(__file__).resolve().parent
OUT = ROOT / 'results_linear_baseline'


def main():
    OUT.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='baseline_curves_') as folder:
        lib = bind(ct.CDLL(str(build(folder))))

        def baseline(t=25, soc=50, soh=90):
            arrays = [(ct.c_float * 8)() for _ in range(4)]
            if not lib.LP_GetBaseline(t, soc, soh, *arrays):
                return None
            return dict(zip(('center', 'low', 'high', 'noise'),
                            [list(a) for a in arrays]))

        plt.rcParams.update({'font.sans-serif': ['Microsoft YaHei', 'DejaVu Sans'],
                             'axes.unicode_minus': False, 'font.size': 10})
        fig, axes = plt.subplots(2, 3, figsize=(15, 8.5))
        colors = ['#1776c7', '#d86122', '#159a83']
        cases = [('温度 (℃)', 't', [15, 25, 35, 45], 'SOC=50%，SOH=90%'),
                 ('SOC (%)', 'soc', [10, 50, 100], '温度=25℃，SOH=90%'),
                 ('SOH (%)', 'soh', [80, 85, 90, 95, 100], '温度=25℃，SOC=50%')]
        rows = []
        for col, (label, key, nodes, fixed) in enumerate(cases):
            xs = sorted(set(nodes + [nodes[0]+(nodes[-1]-nodes[0])*i/180 for i in range(181)]))
            samples = [baseline(**{key: x}) for x in xs]
            for x, sample in zip(xs, samples):
                if sample is None:
                    raise AssertionError((key, x))
                for i, frequency in enumerate([1, 10, 100]):
                    rows.append(dict(axis=key, x=x, frequency_hz=frequency,
                                     real_mohm=sample['center'][i], imag_mohm=sample['center'][i+4],
                                     real_low=sample['low'][i], real_high=sample['high'][i],
                                     imag_low=sample['low'][i+4], imag_high=sample['high'][i+4]))
            for row in range(2):
                ax = axes[row, col]
                for i, frequency in enumerate([1, 10, 100]):
                    k = i+4*row
                    ax.plot(xs, [s['center'][k] for s in samples], color=colors[i], label=f'{frequency} Hz', lw=2)
                    ax.scatter(nodes, [baseline(**{key: x})['center'][k] for x in nodes],
                               color=colors[i], s=25, zorder=3)
                ax.set(title=fixed if row == 0 else '', xlabel=label,
                       ylabel=('实部 Re' if row == 0 else '虚部 Im')+' (mΩ)')
                ax.grid(alpha=.2)
                ax.set_xticks(nodes)
                if row == 0:
                    ax.legend(frameon=False)
        fig.suptitle('中大正常电芯基线：温度 / SOC / SOH 分段线性匹配', fontsize=18)
        fig.text(.5, .025, '圆点：原始基线节点　实线：MCU 算法插值　虚部保留原符号；曲线为基线中心值',
                 ha='center', fontsize=11)
        fig.tight_layout(rect=(0, .05, 1, .95))
        fig.savefig(OUT/'baseline_curves.png', dpi=150)
        fig.savefig(OUT/'baseline_curves.svg')
        plt.close(fig)
        with (OUT/'baseline_curves.csv').open('w', newline='', encoding='utf-8-sig') as f:
            writer = csv.DictWriter(f, fieldnames=list(rows[0]))
            writer.writeheader(); writer.writerows(rows)
        example = dict(temperature_c=32.6, soc_pct=98, soh_pct=100,
                       model='0x0303', feature_order=['Re1','Re10','Re100','Re1000','Im1','Im10','Im100','Im1000'],
                       baseline_mohm=baseline(32.6, 98, 100))
        (OUT/'example_32.6C_SOC98_SOH100.json').write_text(json.dumps(example, ensure_ascii=False, indent=2), encoding='utf-8')
        import _ctypes
        _ctypes.FreeLibrary(lib._handle)
        del lib
    print(OUT/'baseline_curves.png')


if __name__ == '__main__':
    main()
