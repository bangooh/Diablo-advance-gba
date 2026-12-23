from pad import *
import csv
begin('class27','p27/zero.sav')
for i in range(3):
 for mode in ['idle','move','button','hit','low','repeat']:
  core.loadstate(('tests/cls26%d/s'%i).encode())
  press(22);x,y=rd(0x25f98),rd(0x25f94)
  if i==1 or mode=='hit':
   for a in (0x28a54,0x28a64):core.poke(a,x);core.poke(a+4,y+(230 if mode=='hit' else 510))
   core.poke(0x28a6c,0x60006000);core.putb(0x28a70,30 if mode=='hit' else 6)
  core.poke(0x39f80,0)
  if mode=='low':core.poke(0x28a48,1)
  press(7);start=rd(0x2970c)
  f=open('p27/ability%d%s.csv'%(i,mode),'w',1)
  c=csv.writer(f);c.writerow(['frame','tick','hp','mana64','foe64','mode','x','y'])
  for j in range(0,1120 if mode=='idle' else 405,3):
   if mode=='hit' and j==81:core.putb(0x28a70,30)
   c.writerow([j,rd(0x2970c)-start,rd(0x28a48),rd(0x39f80),word(0x28a6c),rd(0x25f70),*pos()])
   k=2 if j<15 else {'move':16,'button':1,'repeat':2}.get(mode,0) if 84<=j<108 else 0
   press(3,k)
   if j in (33,111,339,960) and mode in ['idle','move']:pic('%d%s%d'%(i,mode,j))
  f.close()
core.stop()
