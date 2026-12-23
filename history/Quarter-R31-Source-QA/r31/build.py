from props import *
from testlz import pack11
from hashlib import sha256
import csv
assert sha256(d).hexdigest()=='b1b7591789a6d959c666005c4e7d1b5227bf3e9f3ccf322ff06f99eee66bd194'
b=bytearray(d);edits={}
def choose(t,i,p):
 m=np.zeros_like(p,bool)
 if t==0xb89e4 and 3384<=i<=3415:
  g,v=groups(p);m[-3:]=g[-3:]&(v[-3:]==1)&np.isin(p[-3:],[142,114])
 if t==0x1244fc:m=strict(p)
 if t==0x1e011c and i==5:
  g,v=groups(p);m=g&(v==1)
 if t==0x1d0630 and i in [0,3]:
  for y in range(50 if i==0 else 31,len(p)):
   q=np.flatnonzero(p[y]!=255)
   for x in (q[0],q[-1]):m[y,x]=blue[p[y,x]]
  m[-1]=blue[p[-1]]
  if i==0:
   m[38:42,67]=blue[p[38:42,67]]
   m[37,66]=blue[p[37,66]]
 return m
for t,i,a,l,r,p in blocks(d):
 m=choose(t,i,p)
 if not m.any():continue
 q=p.copy();q[m]=255
 assert l&32768 and d[a] in (17,33)
 z=pack11(q) if d[a]==17 else huffman(d[a:a+6],q)
 assert len(z)<=l&32767,(i,len(z),l&32767)
 b[a:a+len(z)]=z;edits[a]=(t,i,p,q)
for t,i,a,p in raw(d):
 m=choose(t,i,p)
 if m.any():
  q=p.copy();q[m]=255;b[a:a+p.size]=q.tobytes();edits[a]=(t,i,p,q)
b=bytes(b)
seen=set()
def verify(a,p,q):
 if a in edits:
  assert np.array_equal(q,edits[a][3]) and np.all((p==q)|((q==255)&blue[p]))
  seen.add(a)
 else:assert np.array_equal(p,q)
for left,right in zip(frames(d),frames(b),strict=True):
 assert left[:4]==right[:4];verify(left[2],left[-1],right[-1])
for left,right in zip(raw(d),raw(b),strict=True):
 assert left[:3]==right[:3];verify(left[2],left[-1],right[-1])
assert seen==edits.keys()
with open('edits.csv','w')as f:
 w=csv.writer(f);w.writerow('table frame offset x y old new'.split())
 for a,(t,i,p,q)in edits.items():
  for y,x in zip(*np.where(p!=q)):w.writerow([hex(t),i,hex(a),x,y,p[y,x],255])
for t in (0xb89e4,0x1244fc,0x1e011c,0x1d0630):
 e=[int((p!=q).sum())for k,i,p,q in edits.values()if k==t];print(hex(t),len(e),sum(e))
Path('r31.gba').write_bytes(b);print(sha256(b).hexdigest())
