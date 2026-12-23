import csv,statistics as st
from pathlib import Path
def rows(n):
 return list(csv.DictReader(open(f'r{n}/R{n}-samples.csv')))
a,b=map(rows,[47,48])
assert len(a)==len(b)==194
for x,y in zip(a,b):
 assert all(x[k]==y[k] for k in ('mode','seed','floor','x','z','types'))
for m in ['idle','clear','walk','fight']:
 r=[(x,y) for x,y in zip(a,b) if x['floor']!='0' and x['mode']==m]
 print(m,'mean, min, rolling low, distance mean')
 for group in zip(*r):
  vals=[float(x['fps']) for x in group]
  print(round(st.mean(vals),3),min(vals),min(float(x['lowest60fps']) for x in group),round(st.mean(float(x['distance_tiles']) for x in group),3))
 deltas=[(float(y['fps'])-float(x['fps']),x['floor'],x['seed']) for x,y in r]
 print('gains ties losses',sum(d>0 for d,*_ in deltas),sum(d==0 for d,*_ in deltas),sum(d<0 for d,*_ in deltas),min(deltas),max(deltas))
p=Path('r48/r47.poses').read_bytes()
assert len(p.splitlines())==192 and p==Path('r48/r48.poses').read_bytes()
print('192 matching poses, BG2 parameters / cache / 240x112 viewport')
