from pathlib import Path
def log(name):
 s=Path(name).read_text()
 assert 'end f980/980' in s
 return {(int(a[0]),int(a[1])):a for l in s.splitlines() if l[0].isdigit() and (a:=l.split())}
def xy(a):return tuple(int(i,16) for i in a[6][2:].split('/'))
def yaw(a):return int(a[7][3:],16)
r=log('run.log')
t=log('turn.log')
e=log('check/exit.log')
for i in range(2):
 assert xy(r[600,i])!=xy(r[700,i])
 assert (yaw(r[700,i])!=yaw(r[780,i]))==(i==0)
 assert (yaw(r[780,i])!=yaw(r[920,i]))==(i==1)
 assert 'anglesff' in t[960,i]
 assert e[960,i][2:4]==['m9','p0'] and 'tag0' in e[960,i]
 for f in [600,700,780,920]:
  a,b=r[f,i],r[f,1-i]
  assert a[5]=='class'+str(i)
  x,z=xy(b)
  w=int(a[10][5:],16)
  assert abs(x-(w&65535))<=1 and abs(z-(w>>16))<=1
  d=int(b[8][3:],16)
  assert 'facing'+str(((d-yaw(a)+16)//32+4)%8) in a
 print('PASS P%d movement, independent yaw, peer location and nearest octant, all eight rendered, menu exit'%(i+1))
if Path('source.sav').exists():
 for p in ['check/g.sav','check/h.sav']:assert Path(p).read_bytes()==Path('source.sav').read_bytes()
 print('PASS both test save copies unchanged')
