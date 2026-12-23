from metric import *
from pathlib import Path
from PIL import ImageDraw,ImageFont
out=np.fromfile(next(Path('.').glob('*R16.gba')),'u1')
for lo,hi in [(0,240),(240,751),(751,982)]:
 a=out[ind[lo:hi]]
 assert np.all(a[:,[0,-1]]==a[0,0])
 print(lo,hi,len(a),'matched')
for i in range(16):
 a=out[0x1837f48+np.array([0,1,2,3,6,7,8,9])[:,None,None]*40960+i*2560+np.arange(2560).reshape(80,32).T]
 assert np.all(a[:,[0,-1]]==a[0,0])
print('8 materials x 16 shades matched')
for s in (0,7,17):
 for i in range(9,13):
  data=Path(f'/dev/shm/r316/cold/seed{s}/s{i}').read_bytes()
  block=out[0xa87f6:0xa87f6+15360].reshape(15,4,8,4,8).transpose(0,1,3,2,4).tobytes()
  assert data[4096:4096+len(block)]==block
  print(s,i,'VRAM OK')
m=Image.new('RGB',(1000,1390),'#17181b');d=ImageDraw.Draw(m)
def label(x,y,a):
 d.text((x,y),a,font=ImageFont.truetype('/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc',20,index=1),anchor='lt',fill='#e7c28c')
label(14,14,'R15    /    보정 전');label(506,14,'R16    /    보정 후')
for i,(f,name,p) in enumerate([(9,'동굴','near'),(11,'동굴','oblique'),(2,'대성당','near'),(7,'지하묘지','oblique'),(16,'지옥','near')]):
 y=55+265*i
 label(14,y,f'{f}층   {name}')
 for x,folder in [(14,'../r15/'),(506,'')]:
  m.paste(Image.open(f'{folder}{p}/0-{f}/out.png').resize((480,224),0),(x,y+26))
m.save('R16-Walls-Caves.png')
for p in ('near','oblique'):
 for s in (0,7,17):
  for f in range(1,17):
   a,z=[np.array(Image.open(f'{folder}{p}/{s}-{f}/out.png').convert('RGB'))for folder in ('../r15/','')]
   print(p,s,f,np.any(a!=z,axis=2).sum())
