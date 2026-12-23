from mg import *
import sys,os
sys.stdout=os.fdopen(os.dup(1),'w',1);os.dup2(os.open('/dev/null',1),1)
boot(sys.argv[1]);seq(open('r32/start').read());press(140)
def status():
 print('town floor xy hp cls head',*[rd(i) for i in [0x25fac,0x29a98,0x25f98,0x25f94,0x28a48,0x28a2c,0x28a50]],'stairs',*[BusRead32(0x3007100+i) for i in (36,40,52,56)])
status();shot('/tmp/q33.png')
def place(x,y):
 for a,v in [(0x25f98,x),(0x25f94,y),(0x32340,x*256),(0x32344,y*256)]:wr(a,v)
place(17*256+128,58*256+128);press(10);press(12,1);press(180);status();shot('/tmp/q33d.png')
x,y=rd(0x25f98),rd(0x25f94)
for i in range(80):wr(0x28a6c+i*40,0)
wr(0x375c0,0);wr(0x3a0c0,0)
press(12);b=snap()
def enemy(i,dx,dy,hp=20000):
 p=0x28a54+i*40
 for a in (p,p+16):wr(a,x+dx);wr(a+4,y+dy)
 wr(p+24,hp*65537);wr(p+28,6);wr(p+32,128);wr(p+36,0)
for mode in ['stairs','portal','clear','mob','lever','full','used','far','emptyPortal']:
 LoadState(b)
 if mode in ['stairs','portal','mob']:
  wr(0x28a2c,1 if mode!='mob' else 0);enemy(0,0,180)
 if mode in ['portal','emptyPortal']:
  BusWrite32(0x3007124,0);BusWrite32(0x3007128,0)
  wr(0x39f84,1);wr(0x39fa4,x);wr(0x39fa8,y)
 if mode=='mob':
  BusWrite32(0x3007124,0);BusWrite32(0x3007128,0)
  for i,(dx,dy) in enumerate([(165,0),(-165,0),(0,-165),(150,150),(-150,-150)],1):enemy(i,dx,dy)
 if mode in ['lever','full','used','far']:
  wr(0x375c0,int(mode!='full'));wr(0x375c4,int(mode=='used'))

  for a,v in [(0x375ca,x),(0x375cc,y+(350 if mode=='far' else 110)),(0x375ce,5),(0x375d0,0)]:BusWrite16(a+0x2000000,v)
  wr(0x39fb0,x+(y<<16));wr(0x39fb4,1+(4<<16));wr(0x3a0c0,1)
  for j in range(40):wr(0x29790+16*(7+j)+4,1+(j<<16))
 hits=rec=active=last=swings=0
 for j in range(180):
  press(1,1 if j<12 or (mode=='mob' and j%16<10) else 0)
  if mode=='mob' and j%60==0:print(j,rd(0x28a24),rd(0x28a20),rd(0x289fc),rd(0x28a00),[BusRead16(0x2028a6c+40*i) for i in range(6)])
  swings+=int(rd(0x296d8)!=0 and not last);last=rd(0x296d8)
  hits+=bool(rd(0x296d8));rec+=bool(rd(0x28a20));active+=bool(rd(0x28a24))
 print(mode,swings,'town,attack,hit,rec,hp,spent,drop',rd(0x25fac),active,hits,rec,rd(0x28a48),rd(0x375c4),rd(0x3a0c0),hex(rd(0x3aa20)),hex(rd(0x39fb4)),hex(rd(0x375cc)))
