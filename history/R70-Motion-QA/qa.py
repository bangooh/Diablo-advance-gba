from pathlib import Path
from itertools import groupby
for name in ['host','guest','stairs','empty']:
 d=Path(name)
 lines=(d/'pair.log').read_text().splitlines()
 assert 'end f3080/3080' in lines[-1]
 for f in ['h.sav','g.sav']: assert Path(f).read_bytes()==(d/f).read_bytes()
 print(name,'3080 frames each, save fixtures unchanged')
 rows=[l.split() for l in lines]
 if name in ['host','guest']:
  history=[]
  for i in '01':
   r=[v for v in rows if v[0]=='M' and v[2]==i and int(v[1])>=852]
   start=next(j for j,v in enumerate(r) if v[6]=="0" and v[5]=="384")
   r=r[start:]
   print(" first replicated fixture frame",r[0][1])
   assert int(r[0][1])<=880
   assert all(v[6]=='0' for v in r)
   assert set(int(v[7]) for v in r)==set(range(5))
   assert len(set((v[3],v[4]) for v in r))>3
   assert ( r[-1][5]=='0' and r[-1][7:9]==['4','15'])
   h=[(int(k),int(next(g)[1])) for k,g in groupby(r,key=lambda x:x[5])]
   history.append(h)
   print(' side',i,'HP/frame',h,'final position',r[-1][3:5],'death animation end',next(v[1] for v in r if v[7:9]==['4','15']))
   if i=='0': pos=r[-1][3:5]
   else: assert pos==r[-1][3:5]
  assert [v[0] for v in history[0]]==[v[0] for v in history[1]]
  assert all(a[0]>b[0] for a,b in zip(history[0],history[0][1:]))
  print(' HP sample lag in display frames',[b[1]-a[1] for a,b in zip(*history)][1:])
 else:
  for f,expected in zip([1100,1680,2220,2780],[2,3,2,1] if name=='stairs' else [0,1,0,1]):
   a,b=[(d/('map%d-%d'%(f,i))).read_bytes() for i in range(2)]
   assert a==b and len(a)==6400
   x,y=[v for v in rows if v[0]==str(f)]
   assert x[18:22]==y[18:22] and x[15]=='stage0' and y[15]=='stage0'
   assert (0 if x[18]=='town1' else int(x[19][2:])+1)==expected
   print(' ',f,expected,'map equal')
  assert [v[9] for v in rows if v[0]=='3060']==['tag0','tag0']
for name in ['mix','bow','mage','walk']:
 d=Path(name)
 lines=(d/'pair.log').read_text().splitlines()
 assert 'end f3080/3080' in lines[-1]
 for f in ['h.sav','g.sav']: assert Path(f).read_bytes()==(d/f).read_bytes()
 rows=[l.split() for l in lines]
 for i in '01':
  p=[int(r[4],16) for r in rows if r[0]=='P' and r[2]==i and int(r[1])>=880]
  actions={v>>5&7 for v in p}
  gear={v>>8&3 for v in p}
  print(name,i,'received actions',sorted(actions),'armor',sorted(gear))
  if name=='walk':
   assert 1 in actions
   if i=='1':assert 6 in actions
   continue
  assert gear=={0,1,2} and {0,3,4,5}<=actions
  assert any(v&1024 for v in p) and any(v&2048 for v in p)
  if i==('1' if name=='mix' else '0'):assert 2 in actions
  if name in ['mix','bow']:
   dirs={int(r[4],16) for r in rows if r[0]=='D' and r[2]==i and int(r[1])>=2670}
   print(name,i,'direction samples missing',sorted(set(range(0,256,32))-dirs))
   for f in [940,1080,1380]:
    rec=[r for r in rows if r[0]=='P' and r[2]==i and abs(int(r[1])-f)<15]
    assert any((int(r[4],16)>>8&3)==([940,1080,1380].index(f)+1-int(i))%3 for r in rec)
for name in ['hold','bow','mix']:
 rows=[l.split() for l in Path(name+'/pair.log').read_text().splitlines()]
 assert rows[-1][1]=='f3080/3080'
 for i in '01':
  seen={int(r[4],16) for r in rows if r[0]=='D' and r[2]==i and int(r[1])>=2670}
  missing=set(range(0,256,32))-seen
  print(name,i,'8-way test','FAIL '+str(missing) if missing else 'PASS')
  if name!='mix':assert not missing
