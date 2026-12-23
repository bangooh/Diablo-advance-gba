from pathlib import Path
from collections import Counter
import csv
def table(p):return [list(map(int,z))for z in list(csv.reader(open('p27/'+p+'.csv')))[1:]]
assert table('ordinary26')==table('ordinary27')
for key in ['ordinary26','leaders26','leaders27']:
 t=table(key);print(key,len(t),Counter(a[3]for a in t),sum(bool(a[5]&16384) for a in t),sum(0<=a[8]<=a[7]for a in t))
 if key=='leaders27':
  assert len(t)==17280 and all(a[3]==8 and 0<a[4]<=104 and a[7] in (-1,15) for a in t)
  assert all(0<=a[8]<=15 for a in t if a[5]&16384)
with open('p27/roster.csv','w',encoding='utf-8-sig')as out:
 c=csv.writer(out);c.writerow(['층','유형','판정','퀘스트 활성 세 시드 합계','퀘스트 비활성 세 시드 합계'])
 summary=Counter()
 for i in range(1,17):
  pop=[]
  for d in ['r327','r327off']:
   h=Counter()
   for seed in [0,7,17]:
    a=Path(f'/dev/shm/{d}/cold/seed{seed}/f{i}').read_bytes()
    assert a[0x29a98]+1==i
    h.update(a[j+28] for j in range(0x28a54,0x296d4,40)if a[j+24:j+26]!=b'\0\0')
   pop.append(h)
  for k in sorted(set(pop[0])|set(pop[1])):
   cls='퀘스트 호위' if (i,k)in [(4,56),(5,64),(7,37),(13,86)]else '최종층 특별 배치'if i==16 and k in (84,87,96)else '고유 몬스터' if 105<=k<=176 else '고유 몬스터 부하' if k>=177 else '퀘스트 등장인물' if k in (55,97,98,99,103,104) else '일반 출현 범위' if pop[0][k] else '비활성 조건에서만 관측'
   c.writerow([i,k,cls,pop[0][k],pop[1][k]]);summary[cls]+=pop[0][k]
print(summary)
assert sum(summary.values())==3780
