import json,csv,math,statistics as st,base64
from pathlib import Path
hz=16777216/280896
seeds=[0,123457,789013];modes=['idle','clear','walk','fight']
rows=[];results=[]
for n in range(17):
 line=[]
 for m in modes:
  vals=[]
  if n or m in ('idle','walk'):
   for seed in seeds if n else [0]:
    f=Path(str(seed))/('%02d-%s.json'%(n,m))
    v=json.loads(f.read_text());data=v['data'];r=[i[0] for i in data]
    assert len(r)==360 and all(i[5]==0 and i[6]>0 for i in data)
    if m=='fight':assert sum(i[4]>0 for i in data)>0
    fps=sum(r)*hz/360;low=min(sum(r[i:i+60]) for i in range(301))*hz/60
    path=sum(math.dist(a[1:3],b[1:3]) for a,b in zip(data,data[1:]))/256
    rows.append([n,m,seed or 1056808162,*v['start'],sum(r),round(fps,3),round(low,3),round(path,2),round(st.mean(i[3] for i in data),2),sum(i[4]>0 for i in data),str(v['types'])])
    vals.append(fps)
  line.append(round(st.mean(vals),1) if vals else None)
 results.append(line)
 print(n,*line)
with open('Control-samples.csv','w') as f:
 w=csv.writer(f);w.writerow('floor mode seed x z renders fps lowest60fps distance_tiles mean_active attack_samples types'.split());w.writerows(rows)
for m in modes:
 a=[r for r in rows if r[1]==m and r[0]]
 print(m,round(st.mean(i[6] for i in a),2),min(a,key=lambda i:i[6]),min(a,key=lambda i:i[7]),sum(r[6]>=30 for r in a))
