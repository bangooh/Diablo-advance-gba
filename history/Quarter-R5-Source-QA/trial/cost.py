from bench import *
import csv
rows=list(csv.reader(open('../prev/Quarter-R3-Performance.csv',encoding='utf-8-sig')))[1:49]
out=[]
for row in rows:
 i=int(row[0]);s=(0,7,17)['ABC'.index(row[1])]
 p=Path(f'p{s}-{i}')
 a=stat(p,i)[:3];b=stat(work/f'seed{s}/{i}-2',i)[:3]
 assert list(map(int,row[6:9]))==list(a)
 v=[int(l.split()[14])for l in p.open() if l[0].isdigit()]
 rates=[round(sum(lo<=pc<hi for pc in v)*100/1800,2)for lo,hi in [(0x3000ec8,0x300100c),(0x300100c,0x30010b8),(0x3006b90,0x3006d8c),(0x3000000,0x3000328)]]
 out.append(row[:2]+[int(a[0]),int(b[0]),round(100*(b[0]/a[0]-1),2)]+rates)
with open('Combat.csv','w',encoding='utf-8-sig',newline='')as f:
 w=csv.writer(f);w.writerow(['층','배치','R3화면변화','R5화면변화','변화율%','R3압축해제%','R3행경계%','R3스프라이트행%','R3내부RAM 0000~0327%']);w.writerows(out)
d=np.array([r[2:]for r in out])
print(d.mean(0),d[:,1].sum()/d[:,0].sum(),(d[:,2]>0).sum(),(d[:,2]<0).sum())
print([r for r in out if r[4]<0])
print((d[:,:2].reshape(16,3,2).mean(1)*59.7275/1800).round(2))
