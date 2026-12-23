from cleanup import *
out=next(Path('.').glob('Diablo*gba')).read_bytes()
c=collections.Counter();seen=set()
for (t,i,a,l,r,p),(_,_,_,_,_,q) in zip(frames(d),frames(out),strict=True):
 if a in seen:continue
 seen.add(a)
 m=mask(p)
 assert np.all((q==p)|((q==255)&m))
 n=(m&(p==q)).sum()
 if n:
  key=d[a] if l&32768 else 0
  c[key,'miss']+=n;c[key,'blocks']+=1
  u=p.copy();u[m]=255
  if len(np.unique(u))<=64:
   y,x=u.shape
   s=huffman(struct.pack('<BHBB',33,(x*y+1)//2*2+y*2,x,y),u)
   if len(s)<=l&32767:c[key,'fit']+=n
print(c)
