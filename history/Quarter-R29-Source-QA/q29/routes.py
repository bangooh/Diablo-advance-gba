from lab import *
import math,csv
def coords(a):return struct.unpack_from('<ii',a,0x25f94)[::-1]
def runpath(job):
 n,s,x,y,r,goal=job
 out=[]
 for j,(a,b,k) in enumerate([(0,-1,'40'),(1,0,'20'),(0,1,'80'),(-1,0,'10'),(1,1,'a0'),(-1,1,'90'),(1,-1,'60'),(-1,-1,'50')]):
  u,v=x+int(a*(512 if j<4 else 380)),y+int(b*(512 if j<4 else 380))
  if not (256<=u<20224 and 256<=v<20224):continue
  if type(s)==int and f(s)[0x20455+(v>>8)*80+(u>>8)]!=1:continue
  q=f'route29{n}_{j}'
  cmd=f'clear 40 clear w2028a4c=0 b20376f4=1 w2025fa4=0 w2025f98={u:x} w2025f94={v:x} w2032342={u>>8:x} w2032346={v>>8:x} 32 @p0 '
  cmd+=''.join(f'32:{k} @p{l} 'for l in range(1,6))+' 30 @stop +s 16:1 90 ready 160'
  z=run(q,s,cmd)
  path=Path('tests')/q
  points=[coords((path/('p'+str(l))).read_bytes())for l in range(6)]
  d=[round(math.hypot(i-x,h-y),1) for i,h in points]
  dest=0 if z[0x25fac] else z[0x29a98]+1
  ok=dest==goal and d[0]-d[-1]>55 and min(d)>=r and z[0x25f70]==0
  out.append([n,j,x,y,u,v,k,*d,dest,goal,z[0x25f70],int(ok)])
  if ok:break
 print(n,len(out),out[-1][-1]if out else '-',flush=True)
 return out
jobs=[]
for i in range(1,17):
 p=(root/f's{i}').read_bytes();x,y=struct.unpack_from('<ii',p,0x20124)
 jobs.append(('up'+str(i),i,x-256,y-384,424 if i<=4 else 350,i-1))
 if i<16:
  x,y=struct.unpack_from('<ii',p,0x20134);jobs.append(('dn'+str(i),i,x*256+128,y*256+128,300,i+1))
jobs+=[('town','tests/r29town/s',4480,14976,296,1),('water',2,65*256+128,38*256+128,296,17),('king',3,44*256+128,39*256+128,296,19),('waterout','tests/r29lake/s',3712,17280,296,2),('boneout','tests/r29bones/s',13952,6016,296,6),('kingout','tests/g29king/s',17024,7168,424,3),('redout','reg29d/tests/slain/s',4992,4224,296,15)]
if __name__=='__main__':
 run('kingsrc',3,'clear '+tp(44,39)+' 45 16:1 90 ready 180 +s')
 jobs[-2]=('kingout','tests/kingsrc/s',17024,7168,424,3)
 run('bonesrc',6,'clear '+tp(8,8)+' 40 16:1 90 16:2 90 +s')
 run('redsrc','reg29d/tests/wand/s','clear b2026623=2 60 +s')
 jobs.extend([('bone','tests/bonesrc/s',30*256+128,69*256+128,296,18),('red','tests/redsrc/s',57*256+128,13*256+128,296,20)])
 with open('q29/routes.csv','w')as fp:
  w=csv.writer(fp);w.writerow('name direction anchorX anchorY startX startY key t0 t32 t64 t96 t128 t160 actual expected mode pass'.split())
  for rows in pool(runpath,jobs):w.writerows(rows)
