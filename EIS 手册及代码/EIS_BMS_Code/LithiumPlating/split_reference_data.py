"""One-time separation: normal data with offline training, plating samples with PC."""
import json
from pathlib import Path
ROOT=Path(__file__).resolve().parent
source=ROOT/'data/spectra_reference.json'
host=ROOT.parents[1]/'tools/plating_validation_data'
def clean(obj):
    import math
    if isinstance(obj,dict):return {k:clean(v) for k,v in obj.items()}
    if isinstance(obj,list):return [clean(v) for v in obj]
    if isinstance(obj,float) and not math.isfinite(obj):return None
    return obj
if source.exists():
    rows=clean(json.loads(source.read_text(encoding='utf8')))
    normal=[r for r in rows if r['site']=='SYSU']
    plating=[r for r in rows if r['site']=='SUSTECH']
    host.mkdir(parents=True,exist_ok=True)
    for path,data in [(ROOT/'data/sysu_spectra.json',normal),(host/'sustech_spectra.json',plating)]:
        path.write_text(json.dumps(data,ensure_ascii=False,indent=2,allow_nan=False),encoding='utf8')
        assert len(json.loads(path.read_text(encoding='utf8')))==len(data)
    assert len(normal)+len(plating)==len(rows)==415
    source.unlink() # only the combined snapshot created in this task
    print(f'SYSU={len(normal)}, SUSTECH={len(plating)}; separated successfully')
