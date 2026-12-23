from pathlib import Path
import subprocess as sp,concurrent.futures as cf,numpy as np,sys,struct
from assets import frames
kind=int(sys.argv[3])
yaw=224 if kind==0 else 32
def run(k):
 p=Path(sys.argv[1])/str(k);(p/'shots').mkdir(exist_ok=True,parents=True)
 r=bytearray(Path('isolated.gba').read_bytes())
 struct.pack_into('<I',r,0x1ff0f2c,0xe3a03000+kind)
 if k==1:
  r=bytearray(Path('base.gba').read_bytes())
  if kind:
   art,X,Y=list(frames("lshrineg" if kind==1 else "rshrineg"))[0]
   pos=0x238d30
   r[pos:pos+art.size]=np.where(art==0,255,60).astype('u1').tobytes()
   struct.pack_into('<IHHhh',r,0x1ff0db0+12*14,0x8000000+pos,art.shape[1],art.shape[0],art.shape[1]//2,art.shape[0])
 (p/'test.gba').write_bytes(r)
 x,y=0x2880,0x1a80
 a=int(sys.argv[2]);ox=x+round(.707*(285+(a if kind else -a)))+(int(sys.argv[4]) if not kind and k==0 else 0);oy=y+round(.707*(a+(-285 if kind else 285)))-(int(sys.argv[4]) if kind and k==0 else 0)
 if kind==2:ox,oy=x+round(.707*(a-285))-(int(sys.argv[4]) if k==0 else 0),y+round(.707*(a+285))
 obj=f'w20375c0={int(k>=0)} w20375ca={ox:x} w20375cc={oy:x} b20375ce=1b b20375cf=0 w20375c4={int(kind==2 and k==0)}'
 args=f'-{Path("../r8/paired").resolve()} clear 40 clear {obj} w2025f98={x:x} w2025f94={y:x} w2032342={x>>8:x} w2032346={y>>8:x} w2028a4c={yaw:x} b20376f4=1 5:0 65'
 sp.run([str(Path('../r32/stress').resolve()),'test.gba',*args.split()],cwd=p,stdout=sp.DEVNULL,stderr=(p/'log').open('w'),check=True)
 (p/'test.gba').unlink()
 last=max((p/'shots').glob('*.rgb'),key=lambda x:int(x.stem))
 sp.run(['convert','-size','240x160','-depth','8','rgba:'+str(last.resolve()),'-alpha','off','-crop','240x112+0+0','+repage','out.png'],cwd=p,check=True)
 return np.fromfile(last,'u1').reshape(160,240,4)[:112]
with cf.ThreadPoolExecutor(4)as pool:
 b,*shots=pool.map(run,[-1,0,1])
 for a in shots:
  y,x=np.where((a!=b).any(2));print(x.min(),y.min(),np.ptp(x)+1,np.ptp(y)+1)
