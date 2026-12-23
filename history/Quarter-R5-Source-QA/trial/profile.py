from pathlib import Path
from collections import Counter
import subprocess,concurrent.futures as cf
from hashlib import sha256
def pos(p,i):
 b=(p/f'f{i}').read_bytes()
 rd=lambda a:int.from_bytes(b[a:a+4],'little')
 mobs=[(rd(a)//256,rd(a+4)//256)for a in range(0x28a54,0x28a54+40*80,40) if rd(a+24)&65535]
 near=lambda xy:sum((x-xy[0])**2+(y-xy[1])**2<36 for x,y in mobs)
 xy=max(mobs,key=near)
 return (*xy,near(xy),sha256(b[0x28a54:0x28a54+40*80]).hexdigest()[:10])
def run(t):
 s,i=t
 q=Path('/dev/shm/r33')/f'seed{s}'
 x,y,*_=pos(Path('/dev/shm/quarter16')/q.name,i)
 p=Path(f'p{s}-{i}')
 if not p.exists():
  with p.open('w')as out:subprocess.run(['../prev/fixed','base.gba',str(q/f's{i}'),'2',str(x),str(y)],stdout=out,check=True,stderr=subprocess.DEVNULL)
 a=[int(l.split()[14]) for l in p.open() if l[0].isdigit()]
 print(s,i,[(hex(x),n)for x,n in Counter(v&~255 for v in a).most_common(9)],flush=True)
with cf.ThreadPoolExecutor(6)as pool:list(pool.map(run,[(s,i)for i in (7,8,4,16,15,12,1,2,3,5,6,9,10,11,13,14)for s in (17,0,7)]))
