from cold import *
from PIL import Image
import numpy as np
def go(name,state,x,y,yaw,cmd='60',clear=True):
 p=Path(name);(p/'shots').mkdir(exist_ok=True,parents=True)
 args=f'-{state} clear 40 clear w2025f98={256*x+128:x} w2025f94={256*y+128:x} w2032342={x:x} w2032346={y:x} w2028a4c={yaw:x} b20376f4=1 5:0 {cmd}'
 if not clear: args=args.replace('clear ','')
 subprocess.run([str(Path('../r32/stress').resolve()),str(rom.resolve()),*args.split()],cwd=p,stdout=subprocess.DEVNULL,stderr=(p/'log').open('w'),check=True)
 last=max((p/'shots').glob('*.rgb'),key=lambda x:int(x.stem))
 pic=Image.frombytes('RGBA',(240,160),last.read_bytes()).convert('RGB')
 pic.save(name+'.png')
 return pic
if __name__=='__main__':
 go('lake',root/'seed0/s2',65,38,0,'30 16:1 80 ready 60 @f +s',False)
 for name,cmd in [('foul','60 @f'),('clean','b2026611=3 60 @f')]:
  go(name,Path('lake/s').resolve(),22,15,128,cmd)
 go('lava',root/'seed0/s10',34,44,128,'60 20 20')
 go('lava2',root/'seed0/s10',27,35,192)
 go('lava3',root/'seed0/s10',36,34,128)
