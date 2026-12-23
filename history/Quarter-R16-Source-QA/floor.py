import numpy as np,struct
from pathlib import Path
from PIL import Image
pal=np.fromfile('l3.pal',np.uint8).reshape(256,3)
tiles=np.fromfile('l3.til','<u2').reshape(-1,4)
mini=np.fromfile('l3.min','<u2').reshape(-1,10)
raw=Path('l3.cel').read_bytes()
def block(code):
 typ=int(code)>>12;k=int(code)&4095
 l,r=struct.unpack_from('<II',raw,k*4);s=raw[l:r];p=0
 buf=np.zeros((32,32),np.uint8)
 for j in range(32):
  if typ==1:
   x=0
   while x<32:
    t=s[p];p+=1
    if t>127:x+=256-t
    else:buf[31-j,x:x+t]=list(s[p:p+t]);p+=t;x+=t
  else:
   n=2*j+2 if j<16 else (62-2*j if typ in(2,3)else 32)
   if n==0:continue
   x=32-n if typ in(2,4)else 0
   a=p+(x%4)
   buf[31-j,x:x+n]=list(s[a:a+n]);p+=(n+3)&~3
 return buf
print(tiles[6],mini[20],mini[24],mini[384])
def diamond(i):
 return np.hstack([block(k) if k else np.zeros((32,32),'u1') for k in mini[i,-2:]])
if __name__=='__main__':
 ids=[20,24,25,26,384,385,386,387,388,389,390,391]
 z=np.vstack([np.hstack([diamond(i) for i in ids[j:j+4]])for j in range(0,12,4)])
 Image.fromarray(pal[z]).resize((768,288),0).save('orig.png')
