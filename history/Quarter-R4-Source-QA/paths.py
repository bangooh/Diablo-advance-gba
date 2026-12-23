from bench import *
def test(job):
 s,i=job
 p=Path('/dev/shm/r33')/f'seed{s}'
 q=work/p.name
 def run(exe,r,snapshot,log,*extra):
  with log.open('w')as out:subprocess.run([exe,str(r),str(snapshot),'1','0','0',*extra],stdout=out,stderr=subprocess.DEVNULL,check=True)
  return list(map(int,stat(log,i)[:3]))
 log=q/f'ref{i}'
 a=run('prev/meter','base.gba',p/f's{i}',log)
 t=q/f't{i}'
 with t.open('wb')as f:
  for l in log.open():
   if l[0].isdigit():
    z=list(map(int,l.split()));f.write(struct.pack('<III',z[3],z[4],z[12]))
 v=run('./track','base.gba',p/f's{i}',q/f'old{i}',t)
 w=run('./track',rom,q/f's{i}',q/f'new{i}',t)
 print(s,i,*a,*v,*w,flush=True)
with cf.ThreadPoolExecutor(7)as pool:list(pool.map(test,[(s,i)for i in range(1,17)for s in (0,7,17)]))
