import subprocess,os
from pathlib import Path
from PIL import Image
xy=[(54,24),(47,25),(16,55),(72,67),(35,21),(3,34),(47,8),(54,16),(63,3)]
def loc(i):
 x,y=xy[i];return f'w2025f98={x*256+128:x} w2025f94={y*256+128:x} w2032342={x:x} w2032346={y:x} 25 15:1 60'
def run(t,args,ids,save=None,rom=None):
 p=Path(t);(p/'shots').mkdir(parents=True,exist_ok=True)
 if not rom:rom=next(Path('.').glob('*P3-R2.gba'))
 env=os.environ.copy()
 if save:env['SAVE']=str(Path(save).resolve())
 with open(p/'log','w') as f:subprocess.run([str(Path('test').resolve()),str(rom.resolve()),*args.split()],cwd=p,stdout=subprocess.DEVNULL,stderr=f,env=env,check=True,timeout=800)
 im=Image.new('RGB',(480,160*((len(ids)+1)//2)))
 for j,k in enumerate(ids):
  if k<0:k=sorted(int(f.stem) for f in (p/"shots").glob("*.rgb"))[k]
  im.paste(Image.frombytes('RGBA',(240,160),(p/('shots/%02d.rgb'%k)).read_bytes()),(j%2*240,j//2*160))
 im.save(p/'result.png')
start=Path('start').read_text()
if __name__=='__main__':
 import concurrent.futures
 def shop(spec):
  i,n=spec;args=start+'w2029720=2710 '+loc(i)+' 13:80 15'*n+' 14:1 85 14:1 65 14:1 45 15:2 30 15:2 30 15:2 50'
  run('g%d%d'%spec,args,[22,-11,-9,-7,-5,-1])
 with concurrent.futures.ThreadPoolExecutor(5) as pool:list(pool.map(shop,[(i,n) for i in [0,3,6,5,7] for n in range(1,5 if i==0 else 4 if i==3 else 2)]))
