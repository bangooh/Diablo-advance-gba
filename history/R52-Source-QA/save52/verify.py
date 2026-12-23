from pathlib import Path
def val(b,n):return int.from_bytes(b[n:n+4],'little')
def fnv(b):
 h=2166136261
 for v in b:h=((h^v)*16777619)&0xffffffff
 return h
def sav(f):return Path(f+'.sav').read_bytes()
def read(f):
 b=sav(f)
 assert len(b)==131072
 records=[]
 for i in range(2):
  d=b[i*65536:(i+1)*65536]
  if d[0]!=167:continue
  s=d[1:0x3c05]
  assert val(s,0)==0x4451383e and fnv(s[:0x3c00])==val(s,0x3c00),f
  mask=val(s,0x3bac)
  for j in range(20):
   if mask>>j&1:
    a=0x3c05+j*2400
    assert fnv(d[a:a+2400])==val(s,0x3bb0+j*4), (f,j)
  records.append((val(s,4),i,mask))
 print(f,records)
 return max(records)
def state(f):
 d=Path(f).read_bytes()
 return tuple(val(d,a) for a in (0x25fac,0x29a98,0x28a48,0x25f98,0x25f94))
for p in sorted(Path('result').glob('*.png')):
 read(p.stem)
 print('town,index,hp,x,y',state(p.stem+'.ew'))
assert state('from48')==state('origin.ew')==state('town.ew')
assert state('before1')==state('load1')==state('first.ew')
assert state('before2')==state('reload2.ew')==state('reverse.ew')==state('recovered.ew')
assert state('loadrogue.ew')==state('rogue.ew') and state('loadrogue.ew')[2]==45
assert read('second')==(5,0,3)
assert sav('second')[0x3c05:0x4565]==sav('second')[0x13c05:0x14565]
assert sav('fault2')==sav('second')
assert sav('fault3')[:65536]==sav('second')[:65536] and sav('fault3')[65536]==255
for i,e in enumerate([4,910,914,4],1):
 name='fault'+str(i)
 assert val(Path(name+'.ew').read_bytes(),0x30b00)==e
 if e==4:assert read(name)==(6,1,3)
print('PASS')
