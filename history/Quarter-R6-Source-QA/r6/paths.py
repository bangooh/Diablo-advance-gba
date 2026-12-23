from bench import *
def test(job):
 s,i=job
 p=Path('/dev/shm/r34')/f'seed{s}'
 q=work/p.name
 t=q/f'new{i}'
 with t.open('w')as out:subprocess.run(['../track',str(rom),str(q/f's{i}'),'1','0','0',str(p/f't{i}')],stdout=out,stderr=subprocess.DEVNULL,check=True)
 print(s,i,*[int(x)for f in (p/f'ref{i}',p/f'old{i}',t)for x in stat(f,i)[:3]],flush=True)
with cf.ThreadPoolExecutor(3)as pool:list(pool.map(test,[(s,i)for i in range(1,17)for s in (0,7,17)]))
