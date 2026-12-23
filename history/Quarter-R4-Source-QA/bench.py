from pathlib import Path
import concurrent.futures as cf,subprocess,sys
from hashlib import sha256
rom=next(Path('.').glob('*P3-R4.gba'))
root=Path('/dev/shm/quarter16')
work=Path('/dev/shm/r34')
def pos(p,i):
 b=(p/f'f{i}').read_bytes()
 rd=lambda a:int.from_bytes(b[a:a+4],'little')
 mobs=[(rd(a)//256,rd(a+4)//256)for a in range(0x28a54,0x28a54+40*80,40) if rd(a+24)&65535]
 near=lambda xy:sum((x-xy[0])**2+(y-xy[1])**2<36 for x,y in mobs)
 xy=max(mobs,key=near)
 return (*xy,near(xy),sha256(b[0x28a54:0x28a54+40*80]).hexdigest()[:10])
import struct,numpy as np
old=Path('base.gba').read_bytes()
new=rom.read_bytes()
def prep(s,i):
 q=work/f'seed{s}'
 q.mkdir(parents=True,exist_ok=True)
 d=bytearray((Path('/dev/shm/r33')/q.name/f's{i}').read_bytes())
 pc=struct.unpack_from('<I',d,0x5c)[0]
 for l,h in [(0x440,0x554),(0x6978,0x6a08),(0x6a1c,0x6b38)]:
  assert not l<=pc-0x3000000<h,(s,i,hex(pc))
  assert d[0x19000+l:0x19000+h]==old[0x1268+l:0x1268+h]
  d[0x19000+l:0x19000+h]=new[0x1268+l:0x1268+h]
 (q/f's{i}').write_bytes(d)
def stat(p,i):
 a=np.array([list(map(int,l.split()))for l in p.open() if l[0].isdigit() or l[0]=='-'],dtype=np.int64)
 assert np.diff(a[:,2]).any() and len(a)==1801 and not a[:,5:7].any() and (a[:,7]==i-1).all() and a[:,8].min()>0 and not a[:,11].any() and (a[:,9:11]==5).all(),p
 v=np.diff(a[:,1])!=0
 return v.sum(),max(np.diff(np.r_[0,np.where(v)[0]+1,1800])),(np.diff(a[:,2])!=0).sum(),a[:,1]
def sim(job):
 s,i,m=job
 p=root/f'seed{s}'
 q=work/p.name
 x,y,*_=pos(p,i)
 snap=q/f's{i}'
 with (q/f'{i}-{m}').open('w') as out:
  subprocess.run(['prev/fixed' if m==2 else 'prev/meter',str(rom),str(snap),str(m),str(x),str(y)],stdout=out,stderr=subprocess.DEVNULL,check=True)
 print(s,i,m,stat(q/f'{i}-{m}',i)[:3],flush=True)
if __name__=='__main__':
 jobs=[(s,i,m)for m in (2,1,0)for i in (7,12,8,4,16,1,2,3,5,6,9,10,11,13,14,15) for s in (17,0,7)]
 for s,i,m in jobs[:48]:prep(s,i)
 with cf.ThreadPoolExecutor(6)as pool:list(pool.map(sim,jobs[:15] if len(sys.argv)>1 else jobs))
