from pad import *
import csv
begin('rogue'+os.getenv('ROM','normal'),'qa32/blank.sav')
def state():
 return [rd(0x29a98)+1,rd(0x25fac),rd(0x28a2c),word(0x28a6c),rd(0x37700+20*rd(0x28a2c)),word(0x3aa28),word(0x3aa2a),rd(0x28a48)]
def target(dx,dy,hp):
 x,y=rd(0x25f98),rd(0x25f94)
 for a in [0x28a54,0x28a64]:core.poke(a,x+dx);core.poke(a+4,y+dy)
 core.poke(0x28a6c,hp*65537);core.putb(0x28a70,6);core.putb(0x28a71,0);core.putb(0x28a7a,0)
with open('qa32/'+os.getenv('ROM','normal')+'.csv','w')as f:
 w=csv.writer(f);w.writerow(['case','offset']+[prefix+k for prefix in ['before_','after_'] for k in 'floor town class enemyHP XP serial corpse HP'.split()])
 for group in ['stairs','corridor','consecutive']:
  core.loadstate(b'tests/cls261/s')
  if group!='stairs':press(205,16)
  press(35);core.snap()
  for k in range(8):
   if group!='consecutive':core.restore()
   dx,dy=(0,180+64*k) if group=='stairs' else (225+32*k if group=='corridor' else 280,0)
   target(dx,dy,64);a=state();press(18);press(280,1);press(30);b=state()
   print(group,k,a,b);w.writerow([group,dx+dy,*a,*b])
   if k==0:pic(group)
core.stop()
