from stats import *
from hashlib import sha256
import csv
def mem(name,f='ew'):return Path(name+'/'+f).read_bytes()
def hp(m):return sum(rd(m,0x28a6c+40*i)&65535 for i in range(80))
def itemname(i):
 b=buf
 p=rd(b,0x7b01c+36*b[0x7c60c+i])-0x8000000
 return b[p:p+64].split(b'\0')[0].decode('ascii','replace')
buf=rom.read_bytes()
with open('items.csv','w')as out:
 w=csv.writer(out);w.writerow(['ID','Name','after_ID','slot','menu_after_B'])
 for i in range(1,105):
  s='it%03d'%i;x=mem(s,'pre');m=mem(s,'used');z=mem(s)
  assert x[0x297a4]==i and rd(z,0x25f70)==0 and m[0x297a4] in (255,i)
  w.writerow([i,itemname(i),m[0x297a4],m[0x297a6],rd(z,0x25f70)])
for i,k in [(4,44),(8,0),(12,40),(14,46),(88,41),(93,43)]:assert mem('it%03d'%i)[0x297a6]==k
with open('perf.csv','w')as out:
 w=csv.writer(out);w.writerow(['area','P0 updates','P1 updates','P0 max interval','P1 max interval','P0 Hz','P1 Hz'])
 for name,_ in bench('base'):
  old,new=[stats(t+name[4:])for t in ('base','fast')]
  assert min(old[2],new[2])>0
  w.writerow([name[4:],old[0],new[0],old[1],new[1],round(old[0]*59.7275/600,2),round(new[0]*59.7275/600,2)])
 for f in (8,12,16):
  for k in (0,2):
   x,y=[stats(t+'_%d_%d'%(f,k)) for t in ('old','new')]
   w.writerow([str(f)+(' idle' if not k else ' B'),x[0],y[0],x[1],y[1],round(x[0]*59.7275/600,2),round(y[0]*59.7275/600,2)])
with open('graphics.csv','w')as out:
 for i in range(17):
  a,b=[next(Path(t+'v%d/shots'%i).glob('*.rgb')).read_bytes() for t in ('old','new')]
  assert a==b and len(a)==153600 and len(set(a))>8
  print(i,sha256(a).hexdigest(),sep=',',file=out)
with open('balance.csv','w')as out:
 for t in range(3):
  for d in range(3):
   m=mem('char%d%d'%(t,d),'first')
   health=sorted(rd(m,0x28a6c+40*i)>>16 for i in range(80))
   assert m[0x29a8c]==t and rd(m,0x28a48)==[70,45,30][t] and m[0x29794]==[4,8,11][t]
   print(t,d,rd(m,0x28a48),rd(m,0x39f80)/64,health[39:41],file=out)
assert rd(mem('recovery','during'),0x39f80)>512 and rd(mem('recovery','stop'),0x39f80)==rd(mem('recovery'),0x39f80)
assert rd(mem('barrage','during'),0x28a48)==31 and hp(mem('barrage'))<hp(mem('barrage','pre'))
assert rd(mem('arena02','act'),0x28a48)==35
for name in ['arena01','targ21','volley2_1']:assert hp(mem(name))<hp(mem(name,'pre'))
print('PASS')
