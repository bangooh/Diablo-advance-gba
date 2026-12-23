from bench import *
import csv
def one(job):
 s,i=job
 x,y,*_=pos(root/f'seed{s}',i)
 r=[i,'ABC'[(0,7,17).index(s)]]
 for name,path in [('base.gba','r35'),(str(rom),'r36')]:
  z=subprocess.check_output(['./count',name,f'/dev/shm/{path}/seed{s}/s{i}','2',str(x),str(y)],stderr=subprocess.DEVNULL)
  a,b=[list(map(int,l.split()[:11])) for l in z.splitlines()if l.startswith((b'-1 ',b'1799 '))]
  hit,miss,press=[b[k]-a[k] for k in (3,4,6)]
  r.extend([hit,miss,press,round(100*hit/max(hit+miss,1),2)])
 print(*r,flush=True)
 return r
with cf.ThreadPoolExecutor(4) as pool:
 with open('Cache.csv','w',encoding='utf-8-sig',newline='')as f:
  w=csv.writer(f);w.writerow(['층','배치']+[a+b for a in ('R5','R6')for b in ('적중','미스','공간부족','적중률%')])
  w.writerows(pool.map(one,[(s,i) for i in (7,8,4,12,16,1,2,3,5,6,9,10,11,13,14,15)for s in (17,0,7)]))
