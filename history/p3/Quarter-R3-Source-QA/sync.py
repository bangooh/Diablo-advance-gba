from run import *
import struct
def advance(src,suffix):
 tmp=work/'sync'/suffix
 (tmp/'shots').mkdir(parents=True,exist_ok=True)
 for k in range(1,20):
  dst=tmp/'safe'
  subprocess.run([str(Path('../r32/stress').resolve()),str(Path('base.gba').resolve()),'-'+str(src.resolve()),str(k),'+safe'],cwd=tmp,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL,check=True)
  pc=struct.unpack_from('<I',dst.read_bytes(),0x5c)[0]
  if 0x8020000<=pc<0x8030000 or pc==0x1c:return dst,k
 raise ValueError(src)
def retry(t):
 s,i=t
 p=root/f'seed{s}'
 q=work/p.name
 src,k=advance(p/f's{i}',f'{s}-{i}')
 print(s,i,k)
 dst=src.parent/'new'
 snapshot(src,dst)
 for m in (0,1,2):
  for image,state,target in [(Path('base.gba'),src,q/f'old{i}-{m}'),(rom,dst,q/f'{i}-{m}')]:
   with target.open('w')as f:subprocess.run(['./fixed' if m==2 else './meter',str(image),str(state),str(m),*map(str,pos(p,i)[:2])],check=True,stdout=f,stderr=subprocess.DEVNULL)
if __name__=='__main__':
 with cf.ThreadPoolExecutor(2)as pool:list(pool.map(retry,[(0,6),(17,15)]))
