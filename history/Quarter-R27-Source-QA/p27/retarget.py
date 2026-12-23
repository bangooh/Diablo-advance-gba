from pad import *
begin('switch27','p27/re.sav')
core.loadstate(b'tests/cls261/s');press(22);x,y=rd(0x25f98),rd(0x25f94)
def place(j,dx,h):
 for a in (0x28a54+40*j,0x28a64+40*j):core.poke(a,x+dx);core.poke(a+4,y+512)
 core.poke(0x28a6c+40*j,h|(h<<16));core.putb(0x28a70+40*j,6)
core.snap()
for n in range(3):
 core.restore()
 if n:place(0,0,1)
 if n==2:place(1,225,15000)
 press(7);press(15,2);press(240)
 print('targets',n,rd(0x28a48),word(0x28a6c),word(0x28a94),rd(0x28a28))
for t in [65,85,95,99,101,110,125,150,165]:
 core.restore();place(0,0,25000);press(7);base=rd(0x2970c);press(15,2)
 while rd(0x2970c)-base<t:press(2)
 hp=rd(0x28a48);press(15,2);print('recast',t,hp,rd(0x28a48),rd(0x28a28))
core.stop()
