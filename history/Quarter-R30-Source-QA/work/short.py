from pad import *
import csv
rom=sys.argv[1]
assert core.boot((rom+'.gba').encode(),None)==0
f=open('work/'+rom+'short.csv','w',1);c=csv.writer(f);c.writerow(['type','hp','frames','player_hp','enemy_hp','slots','general'])
for k in [93,95,98,156,173,228,245,72,73,74,75]:
 for hp in [10000]:
  core.loadstate(b'tests/cls260/s')
  core.tick(20,0);x,y=rd(0x25f98),rd(0x25f94)
  for a in [0x28a54,0x28a64]:core.poke(a,x+180);core.poke(a+4,y)
  core.poke(0x28a6c,hp*65537);core.putb(0x28a70,k);core.putb(0x28a71,0);core.putb(0x28a7a,0)
  core.poke(0x28a48,0x7000)
  slots=set();gen=set()
  for j in range(180 if hp==1 else 840):
   core.tick(1,1 if k in range(72,76) and 12<j<160 else 0)
   if rd(0x3ff30):slots.add(rd(0x3ff28))
   if word(0x25f68):gen.add(rd(0x3fe94))
  c.writerow([k,hp,j+1,rd(0x28a48),word(0x28a6c),sorted(slots),sorted(gen)])
core.stop()
