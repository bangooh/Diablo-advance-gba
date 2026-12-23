from pad import *
begin('hurt','qa32/blank.sav')
for k in [6,30,133,95,245,50,60,96,100,44,23,56,181,13]:
 core.loadstate(b'tests/cls260/s');press(20);x,y=rd(0x25f98),rd(0x25f94)
 for a in [0x28a54,0x28a64]:core.poke(a,x);core.poke(a+4,y+200)
 core.poke(0x28a6c,10000*65537);core.putb(0x28a70,k);core.putb(0x28a71,0)
 core.trace(k);press(340);print(k,rd(0x28a48))
core.stop()
