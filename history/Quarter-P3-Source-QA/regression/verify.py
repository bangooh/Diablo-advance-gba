from extra import *
import hashlib,csv
assert hashlib.sha256(rom.read_bytes()).hexdigest()=='19725edf083f15b2ca844e7902bb1a415eb23faac3e4589f639989ba8cb906d5'
def inv(m):return [j for j in m[0x29794:0x29a80:16] if j!=255]
def state(m,i):return m[0x26604+i],m[0x26614+i]
def check_save(p,cold):
 p=Path(p)
 x,y=[(p/f).read_bytes() for f in ('before','cold/'+cold)]
 assert (p/'save.sav').stat().st_size==131072,p
 assert x[0x26604:0x26624]==y[0x26604:0x26624] and x[0x29794:0x29a80]==y[0x29794:0x29a80] and x[0x3a0dd]==y[0x3a0dd] and drops(x)==drops(y) and x[0x29a98]==y[0x29a98],p
 return y
with open('checks.csv','w',encoding='utf-8-sig') as out:
 w=csv.writer(out)
 w.writerow(['case','quest','state','stage','items','ground','guardian','result'])
 for i,name in enumerate(finals):
  m=check_save('Q%02d'%i,'ew')
  assert state(m,i)==(3,[2,7,8,4,3,140,2,3,1,4,2,3,3,3,2,7][i]),name
  reward=[88,104,-59,-49,94,0,86,97,93,92,90,-72,98,99,0,0][i]
  if reward:assert abs(reward) in (inv(m) if reward>0 else [d[1] for d in drops(m)]),name
  if i==14:assert m[0x3a0dd]==1
  if i==15:assert m[0x26609]==2
  w.writerow([name,msg(u(0x280298+i*4)),*state(m,i),inv(m),drops(m),m[0x3a0dd],'PASS'])
 for (name,i,_,_),expected in zip(tests,[(2,2),(3,2),(3,4),(2,0),(0,0),(2,1),(3,2),(2,2),(3,2),(3,2),(2,2),(2,4),(2,5),(2,6),(1,0),(1,0),(2,3)],strict=True):
  m=check_save(name,'cold')
  assert state(m,i)==expected,name
  z=Path(name+'/cold/ew').read_bytes()
  r=dict(stone1=92,again9=92,signmid=96,gdrop=88,ghand=88,brain=102,potion=104,rockpick=87,anvilpick=89,mushpick=101).get(name)
  if r:assert inv(z).count(r)==1 and all(d[1]!=r for d in drops(z)),name
  if name in ('stone1','potion'):assert state(z,i)[0]==3
  if name=='again':assert z[0x3a0dd]==1
  if name=='offbut':assert state(z,i)==(0,0)
  w.writerow([name,msg(u(0x280298+i*4)),*state(m,i),inv(m),drops(m),m[0x3a0dd],'PASS'])
print('PASS 16 + 17')
