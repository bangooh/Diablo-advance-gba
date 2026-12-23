from bench import *
import csv
rows=list(csv.reader(open('../prev/Quarter-R3-Performance.csv',encoding='utf-8-sig')))[1:]
out=[]
paths={(s,i):x for s,i,*x in [list(map(int,l.split()))for l in open('paths.log')]}
for row in rows:
 i=int(row[0]);s=(0,7,17)['ABC'.index(row[1])];m=['입구','이동','밀집전투'].index(row[2])
 a=list(map(int,row[6:9]));b=list(map(int,stat(work/f'seed{s}/{i}-{m}',i)[:3]))
 out.append(row[:3]+a+b)
 if m==1 and (s,i) in paths:
  x=paths[s,i]
  if x[:3]!=a:print('Mismatch',i,s,a,x[:3])
  out.append([row[0],row[1],'좌표고정']+x[3:])
k=59.7275/1800
with open('Quarter-R5-Performance.csv','w',encoding='utf-8-sig',newline='')as f:
 w=csv.writer(f);w.writerow(rows and ['층','배치','상황','R3화면변화','R3최장간격','R3내부갱신','R5화면변화','R5최장간격','R5내부갱신','R3화면변화율','R5화면변화율','변화율퍼센트'])
 for r in out:w.writerow(r+[round(r[3]*k,3),round(r[6]*k,3),round(100*(r[6]/r[3]-1),2)if r[3] else ''])
for m in ['입구','이동','밀집전투','좌표고정']:
 t=[r for r in out if r[2]==m]
 if not t:continue
 a=np.array([r[3:]for r in t]);d=a[:,3]-a[:,0]
 print(m,len(t),(a.mean(0)*k).round(3),round(100*d.sum()/a[:,0].sum(),2),sum(d>0),sum(d<0),t[d.argmin()],t[a[:,3].argmin()])
 if len(t)==48:print((a[:,3].reshape(-1,3).mean(1)*k).round(2))
