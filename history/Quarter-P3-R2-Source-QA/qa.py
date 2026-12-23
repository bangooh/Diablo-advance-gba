from pathlib import Path
import subprocess,os
from concurrent.futures import ThreadPoolExecutor
from collections import Counter
rom=next(Path('.').glob('*P3-R2.gba')).resolve()
start=Path('start').read_text().strip()
enter=Path('enter').read_text().strip()
def run(job):
 name,args=job[:2]
 r=job[2] if len(job)>2 else rom
 if r==rom:args=args.replace('../../p1/map/','../map/')
 p=Path(name);(p/'shots').mkdir(parents=True,exist_ok=True)
 with open(p/'log','w') as f:subprocess.run([str(Path('stress').resolve()),str(r),*args.split()],cwd=p,stdout=subprocess.DEVNULL,stderr=f,check=True,timeout=180)
 stats(name)
def stats(name):
 t=Path(name+'/log').read_text().splitlines()
 rows=[list(map(int,l.split()[1:]))for l in t if l.startswith('S ')]
 print(name,sorted(set(s[0] for s in rows if s[1])),sorted(set(s[2] for s in rows if s[3])),sorted(set(s[4]for s in rows)),max(s[6]for s in rows),rows[-1][-2:], [s for s in t if ' hp' in s][-1],flush=True)
def many(jobs):
 with ThreadPoolExecutor(4)as pool:list(pool.map(run,jobs))
def pos(x,y):return f' w2025f98={x*256+128:x} w2025f94={y*256+128:x} w2032342={x:x} w2032346={y:x} 22'
def jobs():
 for k,settings in [('normal',''),('mute',' w3007114=0'),('off',' w3007114=0 w3007118=0')]:
  yield k,start+settings+' 90 '+enter+' 600 700 12:2 30'
 yield 'title','200 12:8 40'
 yield 'door','-../../p1/map/s1 clear'+pos(21,35)+' 16:1 80 16:1 80'
 yield 'arena','-../../p1/map/s1 clear'+pos(55,59)+' w2028a54=3880 w2028a58=3b80 w2028a6c=500 w2028a6e=500 b2028a70=16 120 420:1 100'
 yield 'end','-../../p1/map/s16 clear 50 w2025fa8=1 840 14:8 80'
 for i in range(1,17):
  b=Path('../p1/map/f%d'%i).read_bytes()
  rd=lambda p:int.from_bytes(b[p:p+4],'little')
  mobs=[(rd(p)//256,rd(p+4)//256)for p in range(0x28a54,0x28a54+40*80,40) if rd(p+24)&65535]
  xy=max(mobs,key=lambda xy:sum((x-xy[0])**2+(y-xy[1])**2<36 for x,y in mobs))
  yield 'mob%d'%i,'-../../p1/map/s%d w2028a48=7000'%i+pos(*xy)+' 600:1'
if __name__=='__main__':many(jobs())
