from views import *
import numpy as np
def locate(seed,i):
 b=f(i);raw=(root/f's{i}').read_bytes()
 cx,cz,_,_,tx,tz=struct.unpack_from('<6I',raw,0x19000+0x7124);cx>>=8;cz>>=8
 for r in range(3,14):
  for l in range(-r,r):
   for x,z in [(cx+r,cz+l),(cx+l,cz+r),(cx-r,cz+l),(cx+l,cz-r)]:
    if not(2<=x<=77 and 2<=z<=77):continue
    a=0x20455+z*80+x
    swap=int(b[a+80]!=0);d=1 if swap else 80;w=81-d
    if any(b[a+t]!=1 for t in [0,w,-w,-d,-d+w,-d-w]) or any(b[a+t]!=0 for t in [d,d+w,d-w]):continue
    if any(abs(x-u)<=n and abs(z-v)<=n for u,v,n in [(tx,tz,3)]+[(q,h,1) for _,q,h,_,_ in props(b)]):continue
    return x,z,swap
def wall(i):
 xy=locate(0,i)
 if xy:
  x,y,r=xy;capture('wall'+str(i),i,'clear '+tp(x-1,y-1))
pool(wall,range(1,17))
