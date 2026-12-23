from pad import *
import csv
begin('reach','work/new.sav')
with open('work/reach.csv','w') as f:
 c=csv.writer(f);c.writerow(['class','distance','kills','enemy_hp','hero_hp','mode'])
 for i in range(3):
  for d in [180,280,384,512,768,1024]:
   core.loadstate(('tests/cls26%d/s'%i).encode())
   press(20);x,y=rd(0x25f98),rd(0x25f94)
   for a in [0x28a54,0x28a64]:core.poke(a,x);core.poke(a+4,y+d)
   core.poke(0x28a6c,65537);core.putb(0x28a70,6);core.putb(0x28a71,0)
   press(15);press(300,1);pic('%d_%d'%(i,d));c.writerow([i,d,word(0x3aa28),word(0x28a6c),word(0x28a48),rd(0x25f70)])
core.stop()
