from check import *
for k in range(2):
 c=corpses(read('cap25'+str(k),'ew'))
 assert {j for j,t in c}==set(range(9))-{0 if k else 4}
for i,line in enumerate(Path('stairs.csv').read_text().splitlines()[1:],1):
 assert list(map(int,line.split(',')))==[i,i+1,i,i,i+1]
assert i==15
for i in range(40):
 for p in 'az':
  b=read('churn25',p+str(i))
  assert len(corpses(b))==8 and w(b,0x3aa28)==(i+1)*12
assert not corpses(read('churn25','ew'))
for i in range(60):
 for p in 'az':
  b=read('long25',p+str(i))
  assert len(corpses(b))<=8 and b[0x29a98]==0 and w(b,0x25f70)==0
print('PASS. Combat fixture registrations:',w(read('long25','ew'),0x3aa28))
