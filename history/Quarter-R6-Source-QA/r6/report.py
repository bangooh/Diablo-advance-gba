from bench import *
import csv
def load(p):
 rows=list(csv.reader(open(p,encoding='utf-8-sig')))[1:]
 return {(int(i),s,m):list(map(int,t[3:6]))for i,s,m,*t in rows}
prev=load('../trial/Quarter-R5-Performance.csv')
assert len(prev)==192
out=[]
k=59.7275/1800
modes=['입구','이동','밀집전투','좌표고정']
for (i,letter,m),a in prev.items():
 s=(0,7,17)['ABC'.index(letter)]
 job=f'new{i}' if m=='좌표고정' else f'{i}-{modes.index(m)}'
 b=list(map(int,stat(work/f'seed{s}'/job,i)[:3]))
 out.append([i,letter,m]+a+b)
with open('Quarter-R6-Performance.csv','w',encoding='utf-8-sig',newline='')as f:
 w=csv.writer(f);w.writerow(['층','배치','상황','R5화면변화','R5최장간격','R5내부갱신','R6화면변화','R6최장간격','R6내부갱신','R5화면변화율','R6화면변화율','변화율퍼센트'])
 for r in out:w.writerow(r+[round(r[3]*k,3),round(r[6]*k,3),round(100*(r[6]/r[3]-1),2)if r[3] else ''])
for m in ['입구','이동','밀집전투','좌표고정']:
 t=[r for r in out if r[2]==m]
 if not t:continue
 a=np.array([r[3:]for r in t]);d=a[:,3]-a[:,0]
 print(m,len(t),(a.mean(0)*k).round(3),round(100*d.sum()/a[:,0].sum(),2),sum(d>0),sum(d<0),t[d.argmin()],t[a[:,3].argmin()])
 if len(t)==48:print((a[:,3].reshape(-1,3).mean(1)*k).round(2))
with open('Floors.csv','w',encoding='utf-8-sig',newline='')as f:
 w=csv.writer(f);w.writerow(['층']+[m+v+' 화면 변화/초' for m in modes for v in (' R5',' R6')])
 for i in range(1,17):w.writerow([i]+[round(sum(x[j] for x in out if x[0]==i and x[2]==m)*k/3,3)for m in modes for j in (3,6)])
