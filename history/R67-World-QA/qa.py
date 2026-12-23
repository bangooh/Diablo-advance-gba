from pathlib import Path as P
for name in ('levels','empty'):
 d=P(name)
 raw=(d/'pair.log').read_text()
 assert 'end f3080/3080' in raw
 a={(int(z[0]),int(z[1])):z for l in raw.splitlines() if l[0].isdigit() and (z:=l.split())}
 for f,lv in zip([1100,1680,2220,2780],[1,2,1,0] if name=='levels' else [-1,0,-1,0]):
  lines=[a[f,i] for i in range(2)]
  for z in lines:
   assert 'stage0' in z and 'm0' in z and 'tag66334d50' in z
   assert ('town1' if lv==-1 else 'town0') in z and 'lv'+str(max(0,lv)) in z
  for field in ['seed','base','stairs']:
   assert len({s for z in lines for s in z if s.startswith(field)})==1
  b,c=[(d/('map%d-%d'%(f,i))).read_bytes() for i in range(2)]
  assert len(b)==6400 and b==c
  assert lines[0][6]!=lines[1][6]
  print('PASS',name,f,'town' if lv<0 else 'DL'+str(lv+1),'6400 equal cells',lines[0][6],lines[1][6])
 for i in range(2):
  assert 'tag0' in a[3040,i] and 'm9' in a[3040,i] and 'p0' in a[3040,i]
 if name=='levels':
  assert 'class1' in a[1100,1] and 'class0' in a[1100,0]
  for p in ('h.sav','g.sav'):
   if P(p).exists(): assert P(p).read_bytes()==(d/p).read_bytes()
print('PASS both exit to menu')
