from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
import numpy as np
old=Path('../qa')
for name in ['foul','clean','lake']:
 assert (old/(name+'.png')).read_bytes()==Path(name+'.png').read_bytes()
print('Water screens identical')
for s in [0,7,17]:
 for f in range(1,17):
  def state(v):return Path(f'/dev/shm/r{v}/cold/seed{s}/f{f}').read_bytes()[0x20455:0x24f56]
  assert state(318)==state(320)
print('48 map comparisons passed')
m=Image.new('RGB',(1470,754),'#171717')
d=ImageDraw.Draw(m)
for i,(ver,t) in enumerate([('R18','기존 용암'),('R20','거리에 따른 밝기 감소 50% 완화')]):
 x=10+i*730
 d.text((x,13),ver+'   ·   '+t,anchor='lt',font=ImageFont.truetype('/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc',27,index=1),fill='#eed5a2')
 for j,n in enumerate(['lava','lava2']):
  pic=Image.open((Path('.') if i else old)/(n+'.png'))
  m.paste(pic.crop((0,0,240,112)).resize((720,336),0),(x,58+j*346))
  if i:
   a,b=map(lambda im:np.asarray(im).astype(int),[Image.open(old/(n+'.png')),pic])
   changed=(a!=b).any(-1)
   print(n,changed.sum(),'pixels',np.where(changed)[0].max())
   assert changed.any() and (b[changed]>=a[changed]).all() and not changed[112:].any()
m.save('R20-Lava.png')
