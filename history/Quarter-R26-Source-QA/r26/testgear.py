from pad import *
import shutil
shutil.copy('out/lz1/initial.sav','r26/tmp.sav')
begin('gear26','r26/tmp.sav')
seq(load)
prev=None
for z in Path('out/lz1/keys').read_text().split()[9:18]:
 t,k=z.split(':')
 for _ in range(int(t)//8):
  press(8,int(k,16))
  q=byte(0x297a5),rd(0x3aa20),rd(0x25fa4)>0
  if q!=prev:print(info(),q,byte(0x297a6));prev=q
  if q[1]>=0x9ffba00 and q[2]:pic(q[0])
 press(int(t)%8,int(k,16))
core.stop()
