import numpy as np,struct
from pathlib import Path
from PIL import Image
pal=np.fromfile('l1.pal',np.uint8).reshape(256,3)
tiles=np.fromfile('l1.til','<u2').reshape(-1,4)
mini=np.fromfile('l1.min','<u2').reshape(-1,10)
raw=Path('l1.cel').read_bytes()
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
ref=np.zeros((400,400),np.uint8)
for j,row in enumerate([[62,57,58],[61,59,60]]):
 for i,id in enumerate(row):
  for q,t in enumerate(tiles[id-1]):
   x=2*i+q%2;y=2*j+q//2
   for z,c in enumerate(mini[t]):
    if c:
     u=108+(x-y)*32+(z%2)*32;v=165+(x+y)*16-32*(4-z//2)
     b=block(c);r=ref[v:v+32,u:u+32];r[b>0]=b[b>0]
if __name__=='__main__':Image.fromarray(pal[ref]).crop((0,80,400,315)).resize((800,470),0).save('ref.png')
