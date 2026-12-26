"""Independent EIS plating screen. Input: [Hz, Re(ohm), Im(ohm)].

Full-cell Rarc is an Rct-related equivalent parameter, not isolated anode Rct.
Decisions use SYSU-only calibrated aging residuals. No protection actuation.
"""
from __future__ import annotations
import json
import math
from pathlib import Path
from statistics import mean, median

VERSION = "0.1.0"
# direction: -1 means a value BELOW the aging baseline is plating-compatible.
FEATURES = {
    "span_1_1000": ("1–1000 Hz 极化跨度", "mΩ", -1, "polarization"),
    "P_0.1Hz": ("0.1 Hz 总极化", "mΩ", -1, "polarization"),
    "minusIm_0.1Hz": ("0.1 Hz 负虚部", "mΩ", -1, "shape"),
    "arc_peak": ("中频弧峰高", "mΩ", -1, "shape"),
    "phase_1Hz": ("1 Hz 相位", "°", 1, "shape"),
    "LF_slope": ("低频斜率", "", 1, "support"),
    "R0_cross": ("欧姆阻抗 R0", "mΩ", -1, "support"),
    "span_10_1000": ("10–1000 Hz 极化跨度", "mΩ", -1, "support"),
    "Rarc": ("Rct 相关等效弧阻 Rarc", "mΩ", -1, "support"),
}


def finite(v):
    return isinstance(v, (int, float)) and not isinstance(v, bool) and math.isfinite(v)


def interpolate(x, xs, ys):
    if x < xs[0] - 1e-8 or x > xs[-1] + 1e-8:
        raise ValueError("插值范围不足，禁止外推")
    for i in range(1, len(xs)):
        if x <= xs[i]:
            t = (x-xs[i-1])/(xs[i]-xs[i-1])
            return ys[i-1]*(1-t) + ys[i]*t
    return ys[-1]


def fit_arc(points):
    """0.1–1000 Hz R0 + L + R/(1+(jw*tau)^alpha) + Warburg.

    A fit can be displayed even when it fails reliability checks; in that case
    it is explicitly excluded from feature scoring.
    """
    try:
        import numpy as np
        from scipy.optimize import least_squares
    except ImportError:
        return {"valid": False, "reason": "缺少 numpy/scipy，Rct 拟合不可用"}
    a = np.asarray([p[:3] for p in points if .0999999 <= p[0] <= 1000.0001])
    if len(a) < 12:
        return {"valid": False, "reason": "拟合频点不足"}
    f = a[:, 0]; z = (a[:, 1]+1j*a[:, 2])*1000
    grid = np.geomspace(f.min(), f.max(), 55)
    zz = np.interp(np.log(grid), np.log(f), z.real)+1j*np.interp(np.log(grid), np.log(f), z.imag)
    def model(p, ff):
        w = 2*np.pi*ff
        return np.exp(p[0])+1j*w*p[1]*.001+np.exp(p[2])/(1+(1j*w*np.exp(p[3]))**p[4])+np.exp(p[5])*(1-1j)/np.sqrt(w)
    def residual(p):
        e = model(p, grid)-zz
        return np.r_[e.real, e.imag]
    lo = np.array([np.log(.01), -2, np.log(.01), np.log(1e-6), .35, np.log(.0001)])
    hi = np.array([np.log(1000), 20, np.log(2000), np.log(10), 1, np.log(2000)])
    sols = []
    for tau in [.001, .01, .1]:
        p = [np.log(max(.1, min(z.real))), .4, np.log(max(.1, np.ptp(z.real))), np.log(tau), .8, np.log(max(.1, -z[0].imag*np.sqrt(2*np.pi*f[0])*.5))]
        sols.append(least_squares(residual, np.clip(p, lo+1e-8, hi-1e-8), bounds=(lo, hi), max_nfev=600))
    best = min(sols, key=lambda s: s.cost); p = best.x
    rmse = float(100*np.sqrt(np.mean(abs(model(p, f)-z)**2))/np.sqrt(np.mean(abs(z)**2)))
    near = [math.exp(s.x[2]) for s in sols if s.cost <= best.cost*1.05+1e-6]
    spread = (max(near)-min(near))/math.exp(p[2])*100
    # alpha=1 (ideal RC) is allowed. Unresolved R/tau and poor fit are not.
    bounded = any(p[k]-lo[k] < .005 or hi[k]-p[k] < .005 for k in (0, 2, 3))
    valid = bool(best.success and rmse <= 3 and spread <= 10 and not bounded)
    return {"Rarc": math.exp(p[2]), "R0_fit": math.exp(p[0]), "tau": math.exp(p[3]), "alpha": float(p[4]), "error_pct": rmse, "multistart_pct": spread, "valid": valid,
            "reason": "可用" if valid else "单弧模型拟合误差/参数可辨识性不足，不参加识别"}


def extract_features(points, with_fit=True):
    """Reject malformed/truncated spectra instead of returning a normal result."""
    if not isinstance(points, (list, tuple)) or len(points) > 2000:
        raise ValueError("频谱格式错误或超过 2000 点")
    a = []
    for row in points:
        if len(row) < 3 or not all(finite(v) for v in row[:3]):
            raise ValueError("频谱存在非有限数值")
        f, r, im = map(float, row[:3])
        if f <= 0 or r <= 0:
            raise ValueError("频率或阻抗实部非正，先检查测量质量")
        a.append((f, r, im))
    a.sort()
    if len({p[0] for p in a}) != len(a):
        raise ValueError("存在重复频率，请使用一次独立扫频，不能混合多次测量")
    if len(a) < 12 or a[0][0] > .1001 or a[-1][0] < 1000:
        raise ValueError("需要至少 12 点并覆盖 0.1–1000 Hz 的完整频谱")
    logf = [math.log(p[0]) for p in a]
    if any(math.log10(a[i+1][0]/a[i][0]) > .51 for i in range(len(a)-1) if a[i][0] < 1000 and a[i+1][0] > .1):
        raise ValueError("关键频段缺点过多，相邻频率跨度超过 0.5 decade")
    real = [p[1]*1000 for p in a]; imag = [p[2]*1000 for p in a]
    values = {}
    for hz in [.1, 1, 10, 1000]:
        target = max(logf[0], math.log(hz))
        values[hz] = (interpolate(target, logf, real), interpolate(target, logf, imag))
    crosses = []
    for i in range(len(a)-1):
        if a[i][0] >= 10 and a[i+1][0] <= 10000 and imag[i] <= 0 <= imag[i+1] and imag[i+1] != imag[i]:
            crosses.append(real[i]-imag[i]*(real[i+1]-real[i])/(imag[i+1]-imag[i]))
    r0 = crosses[0] if crosses else None
    den = values[.1][0]-values[1][0]
    features = {
        "R0_cross": r0,
        "span_1_1000": values[1][0]-values[1000][0],
        "span_10_1000": values[10][0]-values[1000][0],
        "P_0.1Hz": values[.1][0]-r0 if r0 is not None else None,
        "minusIm_0.1Hz": -values[.1][1],
        "phase_1Hz": math.degrees(math.atan2(values[1][1], values[1][0])),
        "LF_slope": (-values[.1][1]+values[1][1])/den if abs(den) > .01 else None,
        "arc_peak": max(-p[2]*1000 for p in a if 1 <= p[0] <= 1000),
    }
    if features['span_1_1000'] <= 0 or features['arc_peak'] <= 0:
        raise ValueError("频谱未表现出可解析的容性弧，不能应用此基线")
    fit = fit_arc(a) if with_fit else {"valid": False, "reason": "未请求拟合"}
    features['Rarc'] = fit.get('Rarc') if fit['valid'] else None
    return {"features": features, "fit": fit, "n": len(a), "fmin": a[0][0], "fmax": a[-1][0]}


class Detector:
    def __init__(self, model_path=None):
        self.model_path = Path(model_path) if model_path else Path(__file__).with_name('baseline.json')
        self.model = json.loads(self.model_path.read_text(encoding='utf-8'))
        if self.model.get('version') != VERSION:
            raise ValueError("基线版本与算法不匹配")

    def condition(self, temperature, soc, soh):
        if not all(finite(v) for v in (temperature, soc, soh)):
            raise ValueError("必须提供有效的温度、SOC 和 SOH")
        candidates = [c for c in self.model['conditions'] if abs(c['temperature']-temperature) <= 2 and abs(c['soc']-soc) <= 3]
        if not candidates:
            raise ValueError("没有匹配基线：温度容差 ±2°C、SOC 容差 ±3 个百分点")
        c = min(candidates, key=lambda v: abs(v['temperature']-temperature)+abs(v['soc']-soc))
        if not c['soh_min'] <= soh <= c['soh_max']:
            raise ValueError(f"SOH 超出该条件基线 {c['soh_min']:g}–{c['soh_max']:g}%，禁止外推")
        return c

    @staticmethod
    def expected(c, soh, key):
        knots = c['features'].get(key, {}).get('knots', [])
        if not knots or not knots[0][0] <= soh <= knots[-1][0]:
            return None
        return interpolate(soh, [k[0] for k in knots], [k[1] for k in knots])

    def score_features(self, features, temperature, soc, soh):
        c = self.condition(temperature, soc, soh)
        metrics = {}
        for key, (label, unit, direction, family) in FEATURES.items():
            expected = self.expected(c, soh, key); actual = features.get(key)
            cfg = c['features'].get(key, {}); threshold = cfg.get('threshold')
            if expected is None or not finite(actual) or not finite(threshold):
                continue
            residual = actual-expected
            score = direction*residual/threshold
            metrics[key] = {"label": label, "unit": unit, "value": actual, "baseline": expected, "residual": residual, "threshold": threshold, "score": score, "hit": score > 1, "family": family}
        polar = max((m['score'] for m in metrics.values() if m['family']=='polarization'), default=None)
        shape = max((m['score'] for m in metrics.values() if m['family']=='shape'), default=None)
        if polar is None or shape is None:
            return {"status": "insufficient", "label": "指标不足，无法判断", "metrics": metrics}
        # Require both a polarization change and a shape change. Correlated
        # descriptors are not treated as independent probabilities.
        composite = min(polar, shape)
        hit = composite > 1
        return {"status": "suspected" if hit else "no_deviation", "label": "疑似析锂相关偏离" if hit else "未检出明显偏离（不排除析锂）", "score": composite,
                "metrics": metrics, "matched_temperature": c['temperature'], "matched_soc": c['soc'], "soh": soh,
                "interpretation": "分数 > 1 表示极化和频谱形状均超过老化留一电芯阈值；不是概率。"}

    def predict(self, points, *, temperature=None, soc=None, soh=None, conditions_verified=False, cell_family_verified=False):
        result = {"version": VERSION, "model_id": self.model['model_id']}
        if not cell_family_verified:
            return {**result, "status": "unqualified", "label": "请确认与中大基线电芯体系一致"}
        if not conditions_verified:
            return {**result, "status": "unqualified", "label": "测量温度/SOC/静置状态未确认，无法判断"}
        try:
            self.condition(temperature, soc, soh)
            extracted = extract_features(points)
            result.update(extracted)
            result.update(self.score_features(extracted['features'], temperature, soc, soh))
        except (ValueError, TypeError, OverflowError) as exc:
            result.update(status='insufficient', label=str(exc))
        return result

    def compare(self, before, after, *, temperature, soc, soh_before, soh_after):
        """Same-cell anchored residual; evidence only, no new fitted threshold."""
        c = self.condition(temperature, soc, soh_before)
        self.condition(temperature, soc, soh_after)
        rows = {}
        for key in FEATURES:
            b, a = before.get(key), after.get(key)
            eb, ea = self.expected(c, soh_before, key), self.expected(c, soh_after, key)
            if all(finite(v) for v in (b, a, eb, ea)):
                rows[key] = {'delta': a-b, 'aging_delta': ea-eb, 'anchored_residual': (a-b)-(ea-eb)}
        return rows
