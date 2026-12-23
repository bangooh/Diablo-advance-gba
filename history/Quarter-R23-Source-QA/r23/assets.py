def block(code):
 typ=int(code)>>12;k=int(code)&4095
 l,r=struct.unpack_from('<II',raw,k*4);s=raw[l:r];p=0
 buf=np.zeros((32,32),np.uint8)
 if typ==0:return np.frombuffer(s,'u1').reshape(32,32)[::-1]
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
from original import fetch
import struct
import numpy as np
from PIL import Image
from pathlib import Path
ids=[[[62,57,58],[61,59,60]],[[48,71],[50,78]],[[47],[46]],[[0,45,41],[44,43,40],[46,42,39]]]
def extract(i):
 global raw
 get=lambda k:fetch(f'levels\\l{i}data\\l{i}.'+k)
 rgb=get('pal') or fetch('levels\\l4data\\l4_1.pal') or fetch('levels\\l4data\\l4base.pal')
 if not rgb: print('fallback',i);rgb=fetch('levels\\l1data\\l1.pal')
 pal=np.frombuffer(rgb,'u1').reshape(256,3)
 tiles=np.frombuffer(get('til'),'<u2').reshape(-1,4)
 mini=np.frombuffer(get('min'),'<u2').reshape(-1,16 if i==4 else 10)
 raw=get('cel')
 out=np.zeros((430,520),np.uint8)
 for j,row in enumerate(ids[i-1]):
  for k,t in enumerate(row):
   if not t:continue
   for q,m in enumerate(tiles[t-1]):
    x=2*k+q%2;y=2*j+q//2
    for z,c in enumerate(mini[m]):
     if not c:continue
     u=224+(x-y)*32+(z%2)*32;v=180+(x+y)*16-32*(mini.shape[1]//2-1-z//2)
     b=block(c);r=out[v:v+32,u:u+32];r[b>0]=b[b>0]
 im=pal[out].copy();im[out==0]=0
 return im
