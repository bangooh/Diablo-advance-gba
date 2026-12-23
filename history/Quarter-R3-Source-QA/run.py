from pathlib import Path
import concurrent.futures as cf,subprocess,sys
from hashlib import sha256
rom=next(Path('.').glob('*P3-R3.gba'))
root=Path('/dev/shm/quarter16')
work=Path('/dev/shm/r33')
# Change only the old executable bytes in the reference save states.
a=0x1268+0xec8;z=0x1268+0x10d8
old=Path('base.gba').read_bytes()[a:z]
new=rom.read_bytes()[a:z]
def snapshot(src,dest):
 data=src.read_bytes()
 assert data.count(old)==1
 dest.parent.mkdir(exist_ok=True,parents=True)
 dest.write_bytes(data.replace(old,new))
def pos(p,i):
 b=(p/f'f{i}').read_bytes()
 rd=lambda a:int.from_bytes(b[a:a+4],'little')
 mobs=[(rd(a)//256,rd(a+4)//256)for a in range(0x28a54,0x28a54+40*80,40) if rd(a+24)&65535]
 near=lambda xy:sum((x-xy[0])**2+(y-xy[1])**2<36 for x,y in mobs)
 xy=max(mobs,key=near)
 return (*xy,near(xy),sha256(b[0x28a54:0x28a54+40*80]).hexdigest()[:10])
def sim(job):
 s,i,m=job
 p=root/f'seed{s}'
 q=work/p.name
 x,y,*_=pos(p,i)
 snap=q/f's{i}-{m}.sav'
 snapshot(p/f's{i}',snap)
 with (q/f'{i}-{m}').open('w') as out:
  subprocess.run(['./fixed' if m==2 else './meter',str(rom),str(snap),str(m),str(x),str(y)],stdout=out,stderr=subprocess.DEVNULL,check=True)
 print(s,i,m,flush=True)
if __name__=='__main__':
 jobs=[(s,i,m)for m in (2,1,0)for i in (7,12,8,4,16,1,2,3,5,6,9,10,11,13,14,15) for s in (17,0,7)]
 with cf.ThreadPoolExecutor(6)as pool:list(pool.map(sim,jobs[:15] if len(sys.argv)>1 else jobs))
