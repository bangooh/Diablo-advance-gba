from pack import huffman
from check import *
blue=np.zeros(256,bool);blue[[77,82,93,109,114,115,127,142,195,204,206]]=True
def mask(p):
 m=blue[p]
 if not m.any():return m
 h,w=p.shape
 v=np.pad(m.astype('u1')+((p==255)|(p==254)|(p==0)).astype('u1')*16,1,constant_values=16)
 s=sum(v[j:j+h,k:k+w]for j in range(3)for k in range(3))
 return m&(s>=32)&((s&15)<=3)
def clean(b):
 c=collections.Counter();seen=set()
 for t,i,a,l,r,p in frames(d):
  c['records']+=1
  if a in seen:continue
  seen.add(a)
  m=mask(p)
  if not m.any():continue
  c['candidates']+=int(m.sum())
  if not l or l&32768:
   # A literal can be reused by several pixels. Only edit wholly flagged groups.
   if l and (d[a]==33 or (d[a]==17 and len(np.unique(p))<=64)):
    u=p.copy();u[m]=255
    y,w=p.shape
    hdr=d[a:a+6] if d[a]==33 else bytes([33])+d[a+1:a+3]+(bytes([w,y]) if t==0xb89e4 else bytes(2))
    x=huffman(hdr,u)
    if len(x)<=l&32767:
     b[a:a+len(x)]=x;c["changed"]+=int(m.sum());c["blocks"]+=1;continue
   idx=np.unique(r[m.ravel()])
   idx=idx[~np.isin(idx,r[~m.ravel()])]
   assert 0 not in idx
   for j in idx:b[a+j]=255
   total=int(np.isin(r,idx).sum())
  else:
   raw=zlib.decompress(d[a:a+l],-15)
   u=p.copy();u[m]=255
   raw=u.tobytes()+raw[p.size:]
   total=0
   for level in (6,9,4,2):
    z=zlib.compressobj(level,zlib.DEFLATED,-15)
    x=z.compress(raw)+z.flush()
    if len(x)<=l:
     b[a:a+len(x)]=x;total=int(m.sum());break
  c['changed']+=total;c['blocks']+=int(total>0)
 for t,base,n in [(0x1c7df4,0x1c7ecc,18),(0x1e011c,0x1e01f4,18),(0x206d98,0x1d58dd,14),(0x1d0630,0x1d0660,4)]:
  for i in range(n):
   if n==14:o,_,w,h=struct.unpack_from('<IHBB',d,t+12*i)
   else:o,w,h=struct.unpack_from('<IHH',d,t+12*i)
   p=np.frombuffer(b,np.uint8,w*h,base+o).reshape(h,w)
   m=mask(p);c['props']+=int(m.sum());p[m]=255
 print(c)
if __name__=='__main__':
 b=bytearray(d);clean(b)
 for left,right in zip(frames(d),frames(bytes(b)),strict=True):
  p=left[-1];q=right[-1]
  if np.array_equal(p,q):continue
  assert np.all((q==p)|((q==255)&mask(p))),left[:4]
 print('verified')
