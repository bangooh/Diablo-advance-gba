from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import os,struct,subprocess,collections
start=Path('start').read_text().strip()
rom=next(Path('.').glob('*P0.gba')).resolve()
def run(job):
 name,args=job
 p=Path(name);(p/'shots').mkdir(parents=True,exist_ok=True)
 with open(p/'log','w')as log:subprocess.run([str(Path('meter').resolve()),str(rom),*args.split()],cwd=p,stderr=log,stdout=subprocess.DEVNULL,check=True,timeout=120)
 return (p/'ew').read_bytes()
def many(jobs):
 with ThreadPoolExecutor(5) as pool:return list(pool.map(run,jobs))
def load(f):return '-../map/'+('s%d'%f if f else 't')+' '
def pos(x,y):return f' w2025f98={x*256+128:x} w2025f94={y*256+128:x} w2032342={x:x} w2032346={y:x} 22'
def rd(m,o):return int.from_bytes(m[o:o+4],'little')
def rows(name):
 return [(int(x,16),int(d,16),int(f,16),int(h),int(i)) for l in Path(name+'/log').read_text().splitlines() if l.startswith('P ') for _,x,d,f,h,i in [l.split()]]
if __name__=='__main__':
 many([('menu1',start+' 14:8 30 14:10 40 14:1 45'),('menu2',start+' 14:4 40 14:2 40'),('fight',load(1)+' 100 120:1 200:2'),('rot',load(0)+' 300:10')])
