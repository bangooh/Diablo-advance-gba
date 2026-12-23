from pad import *
import csv
begin('pick30','work/new.sav')
with open('work/pick.csv','w') as f:
 c=csv.writer(f);c.writerow(['id','removed','in_bag','general','other'])
 for i in range(1,105):
  core.loadstate(b'tests/cls260/s');press(20)
  x,y=rd(0x25f98),rd(0x25f94)
  core.poke(0x39fb8,x+64+(y<<16));core.poke(0x39fbc,0x0c080001)
  for k in range(4):core.poke(0x3a0f8+4*k,0)
  core.poke(0x29aa0,1);core.poke(0x3a0f8,0x4390488e);core.poke(0x3a100,0x2c000000)
  core.putb(0x3a0fc,i);core.putb(0x3a0fd,16)
  a=set();b=set()
  for j in range(110):
   press(1,1 if 20<=j<82 else 0)
   if word(0x25f68):a.add(rd(0x3fe94))
   if rd(0x3ff3c):b.add(rd(0x3ff34))
  c.writerow([i,byte(0x39fbe)==0,i in [byte(k)for k in range(0x297a4,0x29a80,16)],sorted(a),sorted(b)])
  if i<5:pic(i)
core.stop()
