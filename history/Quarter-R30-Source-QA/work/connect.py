from pathlib import Path
import struct,csv
from collections import deque
def reach(b,start,goal):
 def tile(x,y):return b[0x20455+80*y+x] if 0<=x<80 and 0<=y<80 else 0
 q=deque([start]);seen=set()
 while q:
  x,y=q.popleft()
  if (x,y) in seen:continue
  seen.add((x,y))
  for u,v in [(x-1,y),(x+1,y),(x,y-1),(x,y+1)]:
   if tile(u,v):q.append((u,v))
 return len(seen),*min(((u-goal[0])**2+(v-goal[1])**2,u,v)for u,v in seen)
with open('work/connect.csv','w')as f:
 w=csv.writer(f);w.writerow('seed floor x y a b cells d2 lastx lasty'.split())
 for s in [0,7,17]:
  for i in range(1,16):
   base=Path('/dev/shm/r363/cold/seed%d'%s)
   b=(base/f'f{i}').read_bytes();p=(base/f's{i}').read_bytes()
   start=tuple(struct.unpack_from('<I',b,k)[0]>>8 for k in [0x25f98,0x25f94]);goal=struct.unpack_from('<II',p,0x20134)
   r=reach(b,start,goal);w.writerow([s,i,*start,*goal,*r])
   if r[1]>4:print(s,i,start,goal,r)
