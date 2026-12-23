from summary import *
hz=59.7275/1800
with open('Quarter-R3-Performance.csv','w',encoding='utf-8-sig') as f:
 w=csv.writer(f)
 w.writerow('층 배치 상황 R2화면변화 R2최장간격 R2내부갱신 R3화면변화 R3최장간격 R3내부갱신 R2화면변화율 R3화면변화율 변화율퍼센트'.split())
 for m in [2,1,0]:
  group=[]
  for i in range(1,17):
   rows=[]
   for s,name in [(0,'A'),(7,'B'),(17,'C')]:
    row=compare(i,s,m);rows.append(row)
    w.writerow([i,name,['입구','이동','밀집전투'][m],*row,round(row[0]*hz,3),round(row[3]*hz,3),round((row[3]/row[0]-1)*100,2)])
   group.extend(rows)
   a=np.array(rows).mean(axis=0)
   if m: print(i,'%.2f %.2f %+.1f'%(a[0]*hz,a[3]*hz,(a[3]/a[0]-1)*100))
  v=np.array(group);z=v.mean(axis=0)
  print('TOTAL',m,z*hz, (z[3]/z[0]-1)*100, (v[:,3]>v[:,0]).sum(),(v[:,3]<v[:,0]).sum(),v[:,1].max(),v[:,4].max())
