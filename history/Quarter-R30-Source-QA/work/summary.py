import csv,statistics as s,glob
for v in ['r29','r30']:
 r=list(csv.DictReader(open('work/'+v+'.csv')))
 for m in '123':
  t=[a for a in r if a['mode']==m and int(a['floor'])]
  print(v,m,*(round(s.mean(int(a[k])for a in t)*59.7275/600,2) for k in ['updates','changes']),sum(int(a['silent'])for a in t),max(int(a['peak'])for a in t),sum(int(a['floor'])!=int(a['map'])+1 or int(a['town'])for a in t),[(a['floor'],a['seed'],a['changes'])for a in sorted(t,key=lambda a:int(a['changes']))[:3]])
