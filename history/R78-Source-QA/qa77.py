from mac import *
import math
log=open(sys.argv[1][:-4]+sys.argv[2]+'.log','w')
def run(n,k=0):
 key(k)
 for _ in range(n):frame()
def write(a,x):
 func('BusWrite32',None,u,u)(a,x&0xffffffff)
def setup(hero):
 for arg in ('160 12:8 40 14:1 40 14:1 60 16:'+hero+' 40 14:1 45 14:1 100 160').split():
  s=arg.split(':');run(int(s[0]),int(s[1],16) if len(s)>1 else 0)
 def pos(x,z):
  for a,b in [(0x2025f98,x),(0x2025f94,z),(0x2032340,x<<8),(0x2032344,z<<8)]:write(a,b)
 pos(0x1180,0x3a80);run(18);run(12,1);run(620)
 assert read(0x2025fac)==0
 for j in range(80):write(0x2028a6c+j*40,0)
 func('BusWrite8',None,u,u)(0x20375c0,0)
 pos(0x1880,0xe80)
 write(0x2028a4c,128);write(0x2028a50,128);write(0x2028a00,-1)
 run(20)
 return state()
def enemy(i,angle,length,hp=20479):
 x=0x1880+round(math.sin(math.radians(angle))*length)
 z=0xe80-round(math.cos(math.radians(angle))*length)
 for a,v in [(0,x),(4,z),(16,x),(20,z),(24,hp|20479<<16),(28,0xff0006),(32,0),(36,0)]:
  write(0x2028a54+i*40+a,v)
def trial(s,hero,k,items,face=128):
 reset(s);write(0x2028a50,face)
 for i,v in enumerate(items):enemy(i,*v)
 run(10,k)
 addr=0x20399f0 if k==2 else 0x20296ec if hero=='rogue' else 0x2028a30
 return c.c_int32(read(addr)).value
fails=0;count=0
for hero,h in [('rogue','80'),('warrior','0'),('sorcerer','40')]:
 if hero!=sys.argv[2]:continue
 s=setup(h)
 for k in ([1,2] if h=='80' else [1]):
  for face in [128,160]:
   for sign in [-1,1]:
    for group,expected in [([(90,155),(45,195),(0,300)],2), ([(0,300),(45,195),(90,155)],0), ([(90,155),(45,290)],1), ([(90,180)],0), ([(45,290),(-45,170)],1), ([(90,290),(-90,170)],1), ([(0,300),(0,180)],1), ([(0,260,0),(45,210),(90,160)],1), ([(180,150),(135,160),(-135,190)],-1)]:
     items=[(angle*sign-(face-128)*360/256,*rest) for angle,*rest in group]
     result=trial(s,hero,k,items,face)
     count+=1;fails+=int(result!=expected)
     print(hero,k,face,items,result,expected,'OK' if result==expected else 'FAIL',file=log,flush=True)
  if k==2:
   for side in [-1,1]:
    assert trial(s,hero,k,[(0,250)])==0
    write(0x2028a6c,0)
    enemy(1,side*90,160);enemy(2,side*45,290)
    run(30)
    result=read(0x20399f0)
    count+=1;fails+=int(result!=2)
    print('re-aim',side,result,'OK' if result==2 else 'FAIL',file=log,flush=True)
print(count,fails,file=log)
