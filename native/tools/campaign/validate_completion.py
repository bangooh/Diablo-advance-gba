"""Compile and run ROM integration fixtures against one built native campaign.

Fixtures reduce encounter HP/clear guards to isolate transitions; they are not
an unattended normal-difficulty playthrough or a hardware performance result.
"""
from pathlib import Path
import subprocess,json,concurrent.futures
R=Path(__file__).resolve().parents[2]
out=R/'build/completion-validation';out.mkdir(exist_ok=True)
flags=['-O2','-I/tmp/mgba-0.10.5/include','-I/tmp/mgba-build/include']
rom=R/'Diablo-Quarter-v0.93-campaign-completion.gba';symbols=R/'build/campaign-completion-symbols.txt'
def run(name):
 exe=R/('build/'+name+'-completion-test')
 src=R/('tools/campaign/completion_'+name+'_test.c')
 extra=[str(R/'campaign/port_items/core.c'),str(R/'campaign/port_items/shop.c')] if name=='quests' else []
 compile=subprocess.run(['cc',*flags,str(src),*extra,'/tmp/mgba-build/libmgba.dylib','-Wl,-rpath,/tmp/mgba-build','-o',str(exe)],capture_output=True,text=True)
 if compile.returncode:return dict(test=name,ok=False,compile=compile.stderr)
 with (out/(name+'.txt')).open('w') as log:
  try:r=subprocess.run([str(exe),str(rom),str(symbols),str(out)],stdout=log,stderr=subprocess.STDOUT,timeout=120)
  except subprocess.TimeoutExpired:return dict(test=name,ok=False,timeout=True)
 return dict(test=name,ok=r.returncode==0,returncode=r.returncode)
with concurrent.futures.ThreadPoolExecutor(max_workers=3) as pool:
 results=list(pool.map(run,['water','bone','king','vile','portal','quests','finale','mushroom','rhino']))
(out/'integration-results.json').write_text(json.dumps(results,indent=2)+'\n')
for r in results:print(r,flush=True)
assert all(r['ok'] for r in results)
