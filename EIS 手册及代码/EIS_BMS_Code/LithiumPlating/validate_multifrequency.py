"""Replay raw measurements through the actual firmware C implementation."""
import ctypes as ct
import json
from pathlib import Path
import tempfile
import html
from native_build import build
from generate_multifrequency_reference import generate, FEATURES, csvsave, OUT

ROOT = Path(__file__).resolve().parent
STATUS = ['empty','collecting','computing','no_deviation','suspected','conditions',
          'range','bad_data','aborted','reference','single_frequency_watch']
ARRAYS = ['value','normal','lower','upper','reference','reference_normal','actual_delta',
          'expected_delta','residual','tolerance','deviation_pct','threshold_pct']
class Point(ct.Structure):
    _fields_ = [(s,ct.c_float) for s in ['hz','real','imag']]
class Context(ct.Structure):
    _fields_ = [(s,ct.c_float) for s in ['temperature','soc','soh']]+[('invalid_reasons',ct.c_uint16)]
class Result(ct.Structure):
    _fields_ = [(s,ct.c_float*8) for s in ARRAYS]+[('score',ct.c_float)]+[
        (s,ct.c_uint16) for s in ['reasons','flags','reference_count','current_count']]+[
        (s,ct.c_uint8) for s in ['status','point_count','feature_mask','frequency_mask']]
class Work(ct.Structure):
    _fields_ = [('noise',ct.c_float*8),('profile',ct.c_uint16),('finished',ct.c_uint8),('reserved',ct.c_uint8)]
class History(ct.Structure):
    _fields_ = [('reference',ct.c_float*8),('current',ct.c_float*8)]+[
        (s,ct.c_float) for s in ['reference_soh','reference_temperature','reference_soc',
                               'current_soh','current_temperature','current_soc']]+[
        ('reference_tokens',ct.c_uint32*4),('current_tokens',ct.c_uint32*4),
        ('reference_count',ct.c_uint16),('current_count',ct.c_uint16)]

def bind(lib):
    lib.LP_Begin.argtypes=[ct.POINTER(Point),ct.c_uint16,ct.POINTER(Context),ct.POINTER(Result),ct.POINTER(Work)]
    lib.LP_Step.argtypes=[ct.POINTER(Result),ct.POINTER(Work)];lib.LP_Step.restype=ct.c_uint8
    lib.LP_Classify.argtypes=[ct.POINTER(Context),ct.POINTER(History),ct.POINTER(Result),ct.POINTER(Work),ct.c_uint8,ct.c_uint32]
    lib.LP_RawCount.restype=ct.c_uint16
    lib.LP_RawFeatureAt.argtypes=[ct.c_uint16,ct.c_uint8,ct.POINTER(ct.c_double)]
    lib.LP_RawFeatureAt.restype=ct.c_uint8
    lib.LP_GetBaseline.argtypes=[ct.c_float]*3+[ct.POINTER(ct.c_float)]*4
    lib.LP_GetBaseline.restype=ct.c_uint8
    return lib

def run(lib,s,history=None,mode=0,token=0,soh=None,flags=0):
    pts=(Point*len(s['points']))(*(Point(*p[:3]) for p in s['points']))
    if s.get('soc') is None and not flags:
        flags |= 2  # Never silently replace missing SOC by half charge.
    sh=soh if soh is not None else s.get('soh')
    if sh is None:
        flags |= 4;sh=0
    ctx=Context(s['T'],s.get('soc') or 0,sh,flags)
    r,w=Result(),Work();h=history if history is not None else History()
    lib.LP_Begin(pts,len(pts),ct.byref(ctx),ct.byref(r),ct.byref(w))
    if not lib.LP_Step(ct.byref(r),ct.byref(w)):raise AssertionError('Unexpected nonfinal baseline step')
    lib.LP_Classify(ct.byref(ctx),ct.byref(h),ct.byref(r),ct.byref(w),mode,token)
    return r,w

def record(cell,soh,r):
    out=dict(cell=cell,soh=soh,status=STATUS[r.status],score=r.score,
             feature_mask=r.feature_mask,frequency_mask=r.frequency_mask,
             reference_count=r.reference_count,current_count=r.current_count)
    for name in ARRAYS:
        for k,f in enumerate(FEATURES):out[f+'_'+name]=getattr(r,name)[k]
    return out

def table(rows):
    if not rows:return ''
    keys=list(rows[0])
    def value(v):return f'{v:.3f}' if isinstance(v,float) else str(v)
    return '<table><tr>'+''.join('<th>'+html.escape(k)+'</th>' for k in keys)+'</tr>'+''.join(
        '<tr>'+''.join('<td>'+html.escape(value(r.get(k)))+'</td>' for k in keys)+'</tr>' for r in rows)+'</table>'

def main():
    # The historical entry point now runs the deployed absolute classifier.
    # Paired-change reports remain in results_fourfreq as historical artifacts.
    from validate_absolute import main as validate_current
    validate_current()


if __name__=='__main__':main()
