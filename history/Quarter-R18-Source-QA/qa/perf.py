from cold import *
from hashlib import sha256
def pos(p,i):
 b=(p/f'f{i}').read_bytes()
 rd=lambda a:int.from_bytes(b[a:a+4],'little')
 mobs=[(rd(a)//256,rd(a+4)//256)for a in range(0x28a54,0x28a54+40*80,40) if rd(a+24)&65535]
 near=lambda xy:sum((x-xy[0])**2+(y-xy[1])**2<36 for x,y in mobs)
 xy=max(mobs,key=near)
 return (*xy,near(xy),sha256(b[0x28a54:0x28a54+40*80]).hexdigest()[:10])
def check(job):
 s,i,v=job;p=Path('/dev/shm/r317/cold')/f'seed{s}'
 x,y,*_=pos(p,i)
 a=subprocess.check_output(['./meter',str(rom if v else '../base.gba'),str((root if v else p.parent)/f'seed{s}/s{i}'),'2',str(x),str(y)],stderr=subprocess.DEVNULL)
 t=[list(map(int,l.split()))for l in a.splitlines()if l[:1].isdigit()]
 assert len(t)==600
 return t[-1][2]-t[0][2]
jobs=[(s,i,v) for i in range(1,17) for s in [0,7,17] for v in [0,1]]
with cf.ThreadPoolExecutor(6)as pool:
 for j,r in zip(jobs,pool.map(check,jobs)):print(*j,r,flush=True)
