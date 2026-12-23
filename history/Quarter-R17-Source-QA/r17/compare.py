from cold import *
from PIL import Image,ImageDraw,ImageFont
m=Image.new('RGB',(1490,810),'#17191b')
d=ImageDraw.Draw(m)
def tag(x,y,v):d.text((x,y),v,font=ImageFont.truetype('/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc',28,index=1),fill='#e9ce99',anchor='lt')
for j,(k,s,x,y) in enumerate([(7,0,74,36),(9,17,29,60)]):
 for l,file in enumerate([Path('base.gba'),rom]):
  p=Path('check%d-%d'%(k,l));(p/'shots').mkdir(exist_ok=True,parents=True)
  args=f'-/dev/shm/r316/cold/seed{s}/s{k} clear 40 clear w2025f98={256*x+128:x} w2025f94={256*y+128:x} w2032342={x:x} w2032346={y:x} w2028a4c=40 b20376f4=1 5:0 65'
  subprocess.run([str(Path('../r32/stress').resolve()),str(file.resolve()),*args.split()],cwd=p,stdout=subprocess.DEVNULL,stderr=(p/'log').open('w'),check=True)
  last=max((p/'shots').glob('*.rgb'),key=lambda x:int(x.stem))
  pic=Image.frombytes('RGBA',(240,160),last.read_bytes()).convert('RGB').crop((0,0,240,112))
  tag(18+l*734,14+j*400,f'R{16+l}    /    {k}층  '+('지하묘지' if k==7 else '동굴'))
  m.paste(pic.resize((720,336),0),(18+l*734,55+j*400))
m.save('R17-Walls.png')
