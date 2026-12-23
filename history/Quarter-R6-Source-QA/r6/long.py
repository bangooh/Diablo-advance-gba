from bench import *
def check(job):
 v,s,i=job
 x,y,*_=pos(root/f'seed{s}',i)
 z=subprocess.check_output(['./long','base.gba'if v==5 else str(rom),f'/dev/shm/r3{v}/seed{s}/s{i}','2',str(x),str(y)],stderr=subprocess.DEVNULL)
 a=np.array([list(map(int,l.split()))for l in z.splitlines()if l[:1].isdigit() or l.startswith(b'-')])
 assert len(a)==5401 and not a[:,5:7].any() and (a[:,7]==i-1).all() and a[:,8].min()>0
 print(i,s,v,*(np.diff(a[:,1])!=0).reshape(3,1800).sum(1),flush=True)
with cf.ThreadPoolExecutor(5)as pool:list(pool.map(check,[(v,s,i)for i,s in [(12,0),(12,17),(7,17),(8,0)]for v in (5,6)]))
