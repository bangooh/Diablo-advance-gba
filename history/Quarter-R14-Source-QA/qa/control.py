from scan import props,struct,np
from cold import *
def locate(seed,i):
 f=root/f'seed{seed}/s{i}'
 raw=f.read_bytes();b=np.frombuffer(raw[0x21000:0x61000],np.uint8)
 cx,cz,_,_,tx,tz=struct.unpack_from('<6I',raw,0x19000+0x7124);cx>>=8;cz>>=8
 for r in range(3,14):
  for l in range(-r,r):
   for x,z in [(cx+r,cz+l),(cx+l,cz+r),(cx-r,cz+l),(cx+l,cz-r)]:
    if not(2<=x<=77 and 2<=z<=77):continue
    a=0x20455+z*80+x
    swap=int(b[a+80]!=0);d=1 if swap else 80;w=81-d
    if any(b[a+t]!=1 for t in [0,w,-w,-d,-d+w,-d-w]) or any(b[a+t]!=0 for t in [d,d+w,d-w]):continue
    if any(abs(x-u)<=n and abs(z-v)<=n for u,v,n in [(tx,tz,3)]+[(q,h,1) for q,h in props(b)]):continue
    return x,z,swap
def shot(job):
 seed,i=job
 x,z,t=locate(seed,i)
 p=Path(f'control/{seed}-{i}');(p/'shots').mkdir(exist_ok=True,parents=True)
 x-=1+t;z-=2-t
 args=f'-{root}/seed{seed}/s{i} clear 40 clear w2025f98={256*x+128:x} w2025f94={256*z+128:x} w2032342={x:x} w2032346={z:x} w2028a4c={64 if t else 0:x} b20376f4=1 5:0 65'
 subprocess.run([str(Path('../r32/stress').resolve()),str(Path('isolated.gba').resolve()),*args.split()],cwd=p,stdout=subprocess.DEVNULL,stderr=(p/'log').open('w'),check=True)
 last=max((p/'shots').glob('*.rgb'),key=lambda x:int(x.stem))
 subprocess.run(['convert','-size','240x160','-depth','8','rgba:'+str(last.resolve()),'-alpha','off','-crop','240x112+0+0','+repage','out.png'],cwd=p,check=True)
if __name__=='__main__':
 jobs=[(s,i)for s in [0,7,17]for i in range(1,17)]
 for job in jobs:print(*job,locate(*job))
 with cf.ThreadPoolExecutor(6)as pool:list(pool.map(shot,[j for j in jobs if locate(*j)]))
