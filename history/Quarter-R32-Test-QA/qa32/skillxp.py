from pad import *
begin('hits','qa32/blank.sav')
for i in [0,1,2]:
 for hp in (64,12000):
  core.loadstate(('tests/cls26%d/s'%i).encode());press(20);x,y=rd(0x25f98),rd(0x25f94)
  for a in [0x28a54,0x28a64]:core.poke(a,x);core.poke(a+4,y+260)
  core.poke(0x28a6c,hp*65537);core.putb(0x28a70,6);core.putb(0x28a71,0)
  core.trace(10*i+(hp>64));press(15);press(100,2);print(i,hp,rd(0x28a48),word(0x28a6c),rd(0x37700+20*i),[word(0x3aa28+j*2)for j in range(8)])
core.stop()
