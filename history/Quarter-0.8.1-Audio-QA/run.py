import subprocess,concurrent.futures
from pathlib import Path
rom=next(Path('.').glob('*0.8.1.gba')).resolve()
init=Path('start').read_text().split()
names=['Butcher','Sking01','Laz01','Warlrd01','Garbud01','Zhar01','Snot01','DiabloD']
def run(i):
 p=Path(names[i]);(p/'shots').mkdir(parents=True,exist_ok=True)
 slot=0x2028a54+40*(79 if i in (0,6) else 78)
 args=['w2025fac=0','w2029a98=%x'%[1,16,19,12,3,7,3,15][i]]
 if i in [0,3,4,5,6]:
  args += ['w%x=%x'%(slot+off,val) for off,val in [(0,0x4380),(4,0x1380),(24,100),(28,[55,0,0,104,97,98,99,0][i])]]
 args += ['w202660a=1','w2026610=200','w2026622=400','w202661e=100','w2026606=1','w2026606=100','w202660a=100','w2025fa8=1'][i].split()
 args+=['30','15:1' if i in [4,5,6] else '15','60',str([160,640,670,510,420,600,900,510][i])]
 r=subprocess.run([str(Path('check').resolve()),str(rom),*init,*args],cwd=p,stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,timeout=32)
 (p/'log').write_bytes(r.stderr)
 print(i,r.stderr.decode().splitlines()[-1],flush=True)
if __name__=='__main__':
 with concurrent.futures.ThreadPoolExecutor(5) as pool:list(pool.map(run,range(8)))
