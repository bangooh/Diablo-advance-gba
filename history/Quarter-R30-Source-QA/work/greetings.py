from pad import *
import csv
begin('npc30','work/new.sav')
xy=[(54,24),(47,25),(16,55),(72,67),(35,21),(3,34),(47,8),(54,16),(63,3)]
with open('work/npc.csv','w')as f:
 c=csv.writer(f);c.writerow(['npc','x','y','mode']+[hex(a)for a in range(0x3ff00,0x3ff28,4)]+['general'])
 for j,(x,y) in enumerate(xy):
  core.loadstate(b'tests/r30town/s')
  core.poke(0x25f98,x*256+128);core.poke(0x25f94,y*256+128);core.puth(0x32342,x);core.puth(0x32346,y)
  press(35);v=[]
  for l in range(230):
   press(1,l<16);v.append([rd(a) for a in range(0x3ff00,0x3ff28,4)]+[rd(0x3fe94)])
   if l==48:pic(j)
  c.writerow([j,x,y,rd(0x25f70),*map(max,zip(*v))])
core.stop()
