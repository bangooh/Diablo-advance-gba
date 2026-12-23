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
 s,i=job;p=root/f'seed{s}'
 x,y,*_=pos(p,i)
 a=subprocess.check_output(['./meter',str(rom),str(p/f's{i}'),'2',str(x),str(y)],stderr=subprocess.DEVNULL)
 t=[list(map(int,l.split()))for l in a.splitlines()if l[:1].isdigit()]
 assert len(t)==600 and t[0][2]!=t[-1][2] and all(z[7]==i-1 and not z[11] and z[8] for z in t)
 print(s,i,len(t),flush=True)
with cf.ThreadPoolExecutor(6)as pool:list(pool.map(check,[(s,i)for i in range(1,17)for s in (0,7,17)]))
