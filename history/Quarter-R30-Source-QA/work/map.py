from pad import *
from collections import deque
begin('walk','work/p.sav');seq(load)
print("quest7",byte(0x2660b),byte(0x2661b));print("at",[(k,byte(0x28a70+40*k),byte(0x28a55+40*k),byte(0x28a59+40*k)) for k in range(80) if 29<=byte(0x28a55+40*k)<=41 and 29<=byte(0x28a59+40*k)<=43])
print(info(),[rd(0x1000000+i) for i in (0x7124,0x7128,0x7134,0x7138)])
def path():
 goal=rd(0x1007134),rd(0x1007138)
 x,y=map(int,pos());q=deque([(x,y,[])]);seen=set()
 while q:
  x,y,p=q.popleft()
  if (x,y) in seen:continue
  seen.add((x,y))
  if abs(goal[0]-x)+abs(goal[1]-y)<=2:return p
  for a,b,k in [(1,0,16),(-1,0,32),(0,1,128),(0,-1,64)]:
   u,v=x+a,y+b
   if 0<u<79 and 0<v<79 and byte(0x20455+80*v+u)!=0:q.append((u,v,p+[(u,v,k)]))
 print("reachable",len(seen),min((abs(u-goal[0])+abs(v-goal[1]),u,v)for u,v in seen))
print(path())
for j in range(6,43):print(j,"".join(".#x+"[min(byte(0x20455+j*80+i),3)] for i in range(20,71)))
core.stop()
