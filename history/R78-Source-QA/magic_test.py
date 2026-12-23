from mac import *
import math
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
s=setup('40')
log=open('magic.log','w')
count=0
def test(group,expected,face):
 global count
 reset(s)
 write(0x2028a2c,2);func('BusWrite8',None,u,u)(0x2028a3c,0);write(0x2028a44,0)
 write(0x2028a50,face)
 for i,(a,d) in enumerate(group):enemy(i,a-(face-128)*360/256,d)
 mp=read(0x2039f80)
 run(12,2)
 angle=read(0x2028a50)
 run(45)
 hits=[i for i in range(len(group)) if (read(0x2028a6c+40*i)&65535)<20479]
 print(face,group,expected,angle,hits,mp-read(0x2039f80),file=log,flush=True)
 assert hits==([] if expected<0 else [expected])
 assert mp-read(0x2039f80)==384
 count+=1
for face in (128,160):
 for a in range(0,360,45):
  test([(a,320)],0 if a<=90 or a>=270 else -1,face)
 for sign in [1,-1]:
  test([(sign*90,160),(sign*45,220),(0,380)],2,face)
  test([(sign*90,160),(sign*45,300)],1,face)
  test([(sign*45,380),(-sign*45,220)],1,face)
  test([(sign*90,380),(-sign*90,220)],1,face)
print(count,'PASS',file=log)
