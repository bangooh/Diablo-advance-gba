import struct,ctypes as ct,numpy as np,zlib,collections
from pathlib import Path
import sys
d=(Path(sys.argv[1]) if len(sys.argv)>1 else next(Path('../r6').glob('Diablo*gba'))).read_bytes()
dec=ct.CDLL('./dec.so').decode
dec.argtypes=[ct.c_char_p,ct.c_int,ct.c_void_p,ct.c_void_p,ct.c_int,ct.c_int,ct.c_int,ct.c_char_p]
tab=d[0x1042b4:0x104ab4]
def frames(d):
 for t,f,n,base in [(0xb89e4,'<IHHhhhh',17192,0x71ba78),(0x1244fc,'<IHBBhh',4080,0x1aaccb4)]:
  for i in range(n):
   o,w,h,*r=struct.unpack_from(f,d,t+i*struct.calcsize(f))
   if t==0xb89e4:l=struct.unpack_from('<H',d,0xfbc64+2*i)[0]
   else:l,w,h=w,h,r[0]
   a=base+o
   if not l and t==0xb89e4:
    for q in range(0,h,32):
     o,l,y=struct.unpack_from('<IHH',d,a+q//4)
     assert y==min(32,h-q)
     yield from part(d,t,i,base+o,l,w,y)
   elif not l:
    ref=np.zeros((h,w),np.int32)
    for y in range(h):
     left,right=d[a+2*y:a+2*y+2];q=struct.unpack_from('<H',d,a+2*h+2*y)[0]
     ref[y,left:right]=np.arange(q,q+right-left)
    p=np.frombuffer(d,np.uint8)[a+ref];p[ref==0]=255
    yield t,i,a,l,ref.ravel(),p
   else:yield from part(d,t,i,a,l,w,h)
def part(d,t,i,a,l,w,h):
   s=d[a:a+(l&32767)]
   ref=np.zeros(w*h,np.int32)
   if l&32768:
    p=np.empty(w*h,np.uint8)
    assert dec(s,len(s),p.ctypes.data,ref.ctypes.data,w*h,w,h,tab)==w*h,(i,w,h)
   else:
    raw=zlib.decompress(s,-15);assert len(raw)>=w*h
    p=np.frombuffer(raw,np.uint8,w*h)
   yield t,i,a,l,ref,p.reshape(h,w)
if __name__=='__main__':
 c=collections.Counter()
 for t,i,a,l,r,p in frames(d):
  c[t,d[a] if l&32768 else 0]+=1
 print(c)
