from runbench import *
from shutil import copyfile
from hashlib import sha256
def cold(i):
 p=Path('compat%d'%i);p.mkdir(exist_ok=True)
 src=Path('p1qa/Q%02d'%i)
 copyfile(src/'save.sav',p/'copy.sav')
 env=dict(os.environ,SAVE=str((p/'copy.sav').resolve()))
 (p/'shots').mkdir(exist_ok=True)
 with open(p/'log','w') as log:subprocess.run([str(Path('meter').resolve()),str(lab.rom),*Path('load').read_text().split(),'14:1','430'],cwd=p,env=env,stdout=subprocess.DEVNULL,stderr=log,check=True)
 m=(p/'ew').read_bytes()
 old=(src/'before').read_bytes()
 assert m[0x26604:0x26624]==old[0x26604:0x26624] and m[0x29794:0x29a80]==old[0x29794:0x29a80] and m[0x29a98]==old[0x29a98],i
if __name__=='__main__':
 with ThreadPoolExecutor(4) as pool:list(pool.map(cold,range(16)))
 print('P1 to R2: 16 PASS')
 for tag in ('P1','R2'):
  lab.rom=next(Path('.').glob('*'+tag+'.gba')).resolve()
  many([('still'+tag+str(f),load(f)+' clear 120') for f in range(17)])
 with open('perf/visual.csv','w')as out:
  for f in range(17):
   a,b=[next(Path('still'+tag+str(f)+'/shots').glob('*.rgb')).read_bytes()for tag in ('P1','R2')]
   print(f,a==b,sha256(a).hexdigest(),sha256(b).hexdigest(),sep=',',file=out)
