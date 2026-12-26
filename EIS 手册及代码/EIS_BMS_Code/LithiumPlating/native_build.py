"""Compile the exact firmware algorithm as a Windows DLL for data replay."""
import os
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
SSP = ROOT/'CubeCommon/L3_SSP'


def build(output, source=None, exports=()):
    output = Path(output); output.mkdir(parents=True, exist_ok=True)
    installer = Path(os.environ['ProgramFiles(x86)'])/'Microsoft Visual Studio/Installer/vswhere.exe'
    installation = subprocess.check_output([str(installer), '-latest', '-products', '*', '-requires', 'Microsoft.VisualStudio.Component.VC.Tools.x86.x64', '-property', 'installationPath'], text=True).strip()
    if not installation: raise RuntimeError('MSVC Build Tools required for native C replay')
    msvc = sorted((Path(installation)/'VC/Tools/MSVC').iterdir())[-1]
    kits = Path(os.environ['ProgramFiles(x86)'])/'Windows Kits/10'
    sdk = sorted(p for p in (kits/'Include').iterdir() if (kits/'Lib'/p.name/'ucrt/x64').exists())[-1]
    compiler = msvc/'bin/Hostx64/x64/cl.exe'
    env = dict(os.environ); env['PATH'] = str(compiler.parent)+os.pathsep+env['PATH']
    dll = output/'plating_native.dll'
    cmd = [str(compiler), '/nologo','/utf-8','/W4','/WX','/O2','/fp:precise','/LD',f'/I{SSP}',f'/I{msvc/"include"}',f'/I{sdk/"ucrt"}',str(source or SSP/'SSP_PLATING_Z1.c'),f'/Fo{output/"plating.obj"}',f'/Fe{dll}','/link',f'/LIBPATH:{msvc/"lib/x64"}',f'/LIBPATH:{kits/"Lib"/sdk.name/"ucrt/x64"}',f'/LIBPATH:{kits/"Lib"/sdk.name/"um/x64"}','/EXPORT:LP_Begin','/EXPORT:LP_Step','/EXPORT:LP_Classify','/EXPORT:LP_RawCount','/EXPORT:LP_RawPointAt','/EXPORT:LP_RawFeatureAt','/EXPORT:LP_GetBaseline']+[f'/EXPORT:{name}' for name in exports]
    done = subprocess.run(cmd,env=env,capture_output=True,text=True,encoding='utf8',errors='replace')
    (output/'compile.log').write_text(done.stdout+done.stderr,encoding='utf8')
    if done.returncode: raise RuntimeError(done.stdout+done.stderr)
    return dll
