from pad import *
import csv
page=int(sys.argv[1]);begin('audit27'+str(page),'p27/no%d.sav'%page)
ids=[[0,1,30,31,2,34,20],[32,6,33,3,7,4,8],[10,11,29,12,15,14,13],[18,21,23,24,36,35]]
f=open('p27/other%d.csv'%page,'w',1);c=csv.writer(f)
c.writerow(['spell','kind','distance','mana','hp','damage','ticks','mode'])
for j,spell in enumerate(ids[page]):
 if spell not in (35,36,31,4,1,12,29,14,3,24,6,18,30,20,15,13,21):continue
 core.loadstate(('tests/magic26%d/s'%page).encode())
 seq('14:80 22 '*j+' 14:1 55 14:2 60 18:2 80')
 core.snap()
 for kind in [6,10,14,22,30,34]:
  lv=1
  for d in [384]:
   core.restore()
   for i in range(1,37):core.putb(0x3a0d0+i,lv)
   core.poke(0x39f80,0x5000);core.poke(0x28a48,30)
   x,y=rd(0x25f98),rd(0x25f94)
   for a in (0x28a54,0x28a64):core.poke(a,x);core.poke(a+4,y+d)
   core.poke(0x28a6c,0x40004000);core.putb(0x28a70,kind)
   press(10);t=rd(0x2970c);press(20,2);press(40)
   if lv==1 and d==512:pic(spell)
   press(106)
   c.writerow([spell,kind,d,(0x5000-rd(0x39f80))/64,rd(0x28a48),(16384-word(0x28a6c))/64,rd(0x2970c)-t,rd(0x25f70)])
core.stop()
