import os
os.environ.setdefault('ROM','r32test.gba')
from pad import *
from collections import deque,Counter
import struct
root=Path('qa32')
begin(sys.argv[1], 'qa32/blank.sav')
core.loadstate(str(root/sys.argv[2]).encode())
def level():return 0 if rd(0x25fac) else rd(0x29a98)+1
def status():return (*info()[1:],word(0x3aa28),rd(0x37714),byte(0x2660b),byte(0x2661b))
def logstate(name):
 print(name,status(),flush=True);pic(name);core.dump(str(root/name).encode())
def stairs():return rd(0x1007134),rd(0x1007138)
def walk(goal,rad=.75,limit=700):
 print('go',goal,status(),flush=True)
 X,Y=goal;L=level();blocked=Counter();stuck=0;previous=None;cache={};banned=set()
 def valid(x,y):
  if not(0<x<79 and 0<y<79) or (x,y) in banned:return False
  if (x,y) not in cache:cache[x,y]=bool(byte(0x20455+80*y+x))
  return cache[x,y]
 def path(start):
  q=deque([start]);hist={start:None};best=10000
  while q:
   x,y=q.popleft();r=(X-x)**2+(Y-y)**2
   if r<best:best=r;end=(x,y)
   if r==0:break
   for u,v in [(x+1,y),(x,y+1),(x-1,y),(x,y-1)]:
    if (u,v)not in hist and valid(u,v):hist[u,v]=x,y;q.append((u,v))
  ls=[]
  while end!=start:ls.append(end);end=hist[end]
  return ls[::-1]
 ph=None
 for step in range(limit):
  x,y=pos();a,b=int(x),int(y);start=a,b
  if L!=level():print('transition');return True
  if rd(0x25f70):press(12,2);press(24);continue
  if (x-X-.5)**2+(y-Y-.5)**2<rad**2:return True
  if ph!=start:
   ph=start;route=path(start)
  u,v=route[0] if route else goal
  if len(route)>1:
   s,t=route[1]
   if (abs(s-a)==1 and abs(t-b)==1 and valid(a,t) and valid(s,b)) or s==a or t==b:u,v=s,t
  dx=u+.5-x;dy=v+.5-y
  k=(16 if dx>0 else 32)if abs(dx)>.25 else 0
  if abs(dy)>.25:k|=64 if dy>0 else 128
  if not k:k=16 if dx>0 else 32
  if previous and abs(x-previous[0])+abs(y-previous[1])<.045:stuck+=1
  else:stuck=0
  if step%40==0:print(step,status(),'target',u,v,len(route),stuck,flush=True)
  if (not route and step>35) or stuck>=10:
   if not route or len(banned)>24:break
   banned.add(route[0]);ph=None;stuck=0;continue
  if stuck in [2,4,6,8]:
   press(8);press(42,1);press(10)
  elif stuck in [5,7,9]:press(20,([16,32] if k&192 else [64,128])[int(stuck==7)])
  else:press(17,k)
  previous=(x,y)
 return False
def use():press(15);press(16,1);press(55)

import csv,pad
basepress=press
f=csv.writer(open('qa32/'+sys.argv[1]+'.csv','w'));f.writerow('frames floor town xp serial hp dead_slots'.split())
def enemies():return {i for i in range(80) if 0<word(0x28a6c+40*i)<32768}
def press(n,k=0):
 before=enemies();l=level()
 basepress(n,k)
 f.writerow([pad.frames,level(),rd(0x25fac),rd(0x37714),word(0x3aa28),rd(0x28a48),' '.join(map(str,sorted(before-enemies()))) if level()==l else 'transition'])
press(15)
for j in range(10):
 x,y=pos()
 if not enemies()or level()!=1:break
 g=min([(byte(0x28a55+i*40),byte(0x28a59+i*40)) for i in enemies()],key=lambda pair:(pair[0]-x)**2+(pair[1]-y)**2)
 walk(g,3,90)
 if level()!=1:break
 press(440,1);press(30);logstate(sys.argv[1]+str(j))
core.stop()
