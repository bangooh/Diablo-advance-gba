from longer import *
import csv
def read(s,count):
 r=rows(s)[-count:]
 assert len(r)==count and min(x[3]for x in r)>0
 frames=[i for i in range(1,count) if r[i][2]!=r[i-1][2]]
 return len(frames), max(y-x for x,y in zip(frames,frames[1:]))
def calc(w,loc,k,count,u,v):
 a,c=read(u,count);b,d=read(v,count)
 w.writerow([loc,k,count,a,b,round(a*59.7275/count,2),round(b*59.7275/count,2),round((b/a-1)*100,2),c,d])
 return a,b
with open('perf/results.csv','w')as out:
 w=csv.writer(out)
 w.writerow(['Floor','Key','VBlanks','P1','R2','P1_Hz','R2_Hz','change_pct','P1_max_gap','R2_max_gap'])
 calc(w,'town','Right',600,'fastT','optT')
 def total(pairs):
  a,b=map(sum,zip(*pairs));print(a,b,round((b/a-1)*100,2))
 total(calc(w,f,'A',600,'fast%d'%f,'opt%d'%f)for f in range(1,17))
 for k in (1,0):
  total(calc(w,f,'A'if k else 'idle',1800,f'P1_{f}_{k}',f'R2_{f}_{k}')for f in [8,9,10,12,16])
