from pad import *
import csv
begin('durations','p27/quiet.sav')
for i in range(3):
 core.loadstate(('tests/cls26%d/s'%i).encode());press(22)
 if i==1:
  for a in (0x28a54,0x28a64):core.poke(a,rd(0x25f98));core.poke(a+4,rd(0x25f94)+510)
  core.poke(0x28a6c,0x60006000);core.putb(0x28a70,6)
 core.poke(0x39f80,0);press(7);base=rd(0x2970c)
 f=open('p27/time%d.csv'%i,'w',1);c=csv.writer(f);c.writerow(['tick','hp','mana64']+[hex(j)for j in [*range(0x28a0c,0x28a48,4),0x32350]])
 for j in range(3100 if i==2 else 370):
  c.writerow([rd(0x2970c)-base,rd(0x28a48),rd(0x39f80)]+[rd(q) for q in [*range(0x28a0c,0x28a48,4),0x32350]])
  press(3,2 if j<5 else 0)
 f.close()
core.stop()
