from pathlib import Path
for name in ['before','after','priorwalk','walk']:
 rows=[l.split() for l in Path(name+'/pair.log').read_text().splitlines()]
 assert rows[-1][1]=='f3080/3080'
 print(name)
 for i in [0,1]:
  if 'walk' in name:
   vals=[int(r[3+i])+(4*int(r[5+i]) if name=='walk' else 0) for r in rows if r[0]=='L' and int(r[2])==1-i and 880<=int(r[1])<1120]
   dif=[abs(x-y) for x,y in zip(vals,vals[1:])]
   print('axis',i,'updates',sum(x>0 for x in dif),'max step',max(dif),'total',vals[-1]-vals[0])
  else:
   a=-1;l=[]
   for r in rows:
    if r[0]=='F' and int(r[2])==i and 1180<=int(r[1])<1480:
     v=int(r[3+i])
     if a!=v and v>=0:l.append((int(r[1]),v))
     a=v
   print('side',i,'changes',len(l),'per second',round(len(l)*59.7275/300,2),'first',l[0],'sequence',','.join(str(v) for _,v in l))
