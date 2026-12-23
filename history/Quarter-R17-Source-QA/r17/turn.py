from cold import *
from PIL import Image,ImageDraw,ImageFont
m=Image.new('RGB',(1490,810),'#17191b')
d=ImageDraw.Draw(m)
def tag(x,y,v):d.text((x,y),v,font=ImageFont.truetype('/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc',28,index=1),fill='#e9ce99',anchor='lt')
for j,(k,s,x,y) in enumerate([(7,0,74,36),(9,17,29,60)]):
 for l,file in enumerate([rom,Path("base.gba")]):
  p=Path('turn%d-%d'%(k,l));(p/'shots').mkdir(exist_ok=True,parents=True)
  args=f'-/dev/shm/r316/cold/seed{s}/s{k} clear 40 clear w2025f98={256*x+128:x} w2025f94={256*y+128:x} w2032342={x:x} w2032346={y:x} w2028a4c=40 b20376f4=1 5:0 65 w2028a4c=30 65 w2028a4c=40 65'
  subprocess.run([str(Path('../r32/stress').resolve()),str(file.resolve()),*args.split()],cwd=p,stdout=subprocess.DEVNULL,stderr=(p/'log').open('w'),check=True)
  pics=[Image.frombytes('RGBA',(240,160),t.read_bytes()).convert('RGB').crop((25,14,215,48)) for t in sorted((p/'shots').glob('*.rgb'),key=lambda x:int(x.stem))[-3:]]
  import numpy as np
  a,b,c=map(np.asarray,pics)
  diff=(a!=c).any(2)
  if not l:r17=diff
  else:print(k,'R17',r17.sum(),'R16',diff.sum(),'different mask',(r17!=diff).sum(),'outside center',r17[:,np.r_[0:75,120:190]].sum())
