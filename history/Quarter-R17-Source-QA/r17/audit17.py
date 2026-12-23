from pathlib import Path
import numpy as np
from build import banks
b=Path('base.gba').read_bytes()
params=[(0x13ed80,559),(0x13f63c,560),(0x13fefc,456)]
def lines(f,s):
 def read(v):return Path(f'/dev/shm/r{v}/cold/seed{s}/f{f}').read_bytes()[0x20455:0x24f56]
 a=read(316)
 assert a==read(317),(f,s)
 m=np.frombuffer(a,'u1',6400).reshape(80,80)
 ids=np.frombuffer(a,'<u2',6400,6401).reshape(80,80)
 for d in [0,1]:
  for dr in (-1,1):
   mask=(m==0)&(np.roll(m,dr,axis=d)==1)
   for i,(q,w) in enumerate(zip((ids.T if d else ids),(mask.T if d else mask))):
    yield 1-d,i,q,w
print('floor,total1,before1,after1,total2,before2,after2')
for f in range(1,17):
 k=(f-1)//4-1
 p,n=params[k]
 tab=np.frombuffer(b,'<u2',n*2,p).reshape(n,2)
 counts=np.zeros((2,3),int)
 for s in (0,7,17):
  for d,i,q,w in lines(f,s):
   if f<5 or not w.any():continue
   a=tab[q,d]
   change=((a==np.roll(a,1))|(a==np.roll(a,2)))
   change[:2]=False
   if k==2:change&=(a<788)|(a>=800)
   z=np.where(change,tab[np.array(banks[k])[(np.arange(80)+5*i)%16],d],a)
   for h in (1,2):
    ok=w&np.roll(w,1)&np.roll(w,h);ok[:h]=False
    counts[h-1]+=[ok.sum(),((a==np.roll(a,h))&ok).sum(),((z==np.roll(z,h))&ok).sum()]
 if f>=5:print(f,*counts.flatten(),sep=',')
