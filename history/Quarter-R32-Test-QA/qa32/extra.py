import os
os.environ['ROM']='r32test.gba'
from pad import *
from collections import deque,Counter
import struct
root=Path('qa32')
import csv, pad
begin('extra','qa32/continuous.sav')
core.loadstate(b'qa32/mark99')
basepress=press
stats=csv.writer(open('qa32/extra.csv','w',1));stats.writerow('frame floor town mode hp xp serial x y q7 s7 q15 s15 q5 s5'.split())
def press(n,k=0):
 basepress(n,k)
 stats.writerow([pad.frames,level(),rd(0x25fac),rd(0x25f70),rd(0x28a48),rd(0x37700),word(0x3aa28),*pos(),*[byte(a) for a in (0x2660b,0x2661b,0x26613,0x26623,0x26609,0x26619)]])
def seq(s):
 for item in s.split():
  n,_,k=item.partition(':');press(int(n),int(k or '0',16))
def level():return 0 if rd(0x25fac) else rd(0x29a98)+1
def status():return (*info()[1:],word(0x3aa28),rd(0x37700),byte(0x2660b),byte(0x2661b))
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
  if step%80==0:print(step,status(),'target',u,v,len(route),stuck,flush=True)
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
def run():
 print('start',status(),stairs())
 for task in sys.argv[3:]:
  if task[0]=='r':
   for _ in range(int(task[1:])):use()
   continue
  if task.startswith('floors'):
   for i in range(level(),int(task[6:]or 15)):
    target=stairs()
    if not walk(target,1.61):return
    logstate('approach%d'%i)
    x,y=pos();dx=target[0]+.5-x;dy=target[1]+.5-y;key=(16 if dx>0 else 32) if abs(dx)>abs(dy) else (64 if dy>0 else 128)
    press(14);press(30,key|1);press(110)
    for j in range(26):
     if level()!=i:break
     press(15)
     press(44,1|[0,16,32,64,128,0,0,0][j%8]);press(65)
     if level()==i and j in (8,16,24):press(240,1);press(20)
     if level()!=i:break
     if j%4==3:walk(target,1.27,15)
    press(230)
    logstate('arrival%d'%level())
    if level()!=i+1:return
   return
  if task[0]=='@':logstate(task[1:])
  elif task[0]=='w':
   x,y,r=map(int,task[1:].split(','));ok=walk((x,y),r/100)
   if not ok:return
  elif task=='a':use()
  else:seq(task)

for j in range(100,135):
 file=root/('cmd'+str(j))
 while not file.exists():time.sleep(.3)
 cmd=file.read_text().strip()
 if cmd=='exit':break
 sys.argv=['','continuous','',*cmd.split()]
 run();logstate('mark%d'%j)
core.stop()
