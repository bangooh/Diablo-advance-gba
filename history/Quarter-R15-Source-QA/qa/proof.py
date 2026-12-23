from PIL import ImageDraw,ImageFont
from panel import *
from pathlib import Path
import io,base64
m=Image.new('RGB',(1000,1088),'#17181b');d=ImageDraw.Draw(m)
def label(x,y,a):
 d.text((x,y),a,font=ImageFont.truetype('/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc',20,index=1),anchor='lt',fill='#e7c28c')
label(14,14,'R14    /    보정 전');label(506,14,'R15    /    보정 후')
for i,(f,name) in enumerate([(7,'지하묘지'),(11,'동굴'),(13,'지옥'),(16,'지옥')]):
 y=52+258*i
 label(14,y,f'{f}층   {name}')
 for x,p in [(14,'../r14/near'),(506,'near')]:
  m.paste(Image.open(f'{p}/0-{f}/out.png').resize((480,224),0),(x,y+26))
m.save('R15-Walls.png')
new=np.fromfile(next(Path('.').glob('*R15.gba')),'u1')[ind]
doc=['''<!doctype html><html lang=ko><meta charset=utf-8><meta name=viewport content="width=device-width,initial-scale=1"><title>R15 벽 비교</title><style>body{background:#17181b;color:#fff;margin:16px auto;max-width:1024px;padding:0 10px;font:16px/1.5 system-ui}header{background:#17181b;position:sticky;top:0;padding:8px}summary{padding:14px 0;font-weight:bold;color:#e7c28c;cursor:pointer}main{display:grid;grid-template-columns:repeat(auto-fit,minmax(150px,1fr));gap:14px}img{image-rendering:pixelated;display:block;width:100%}section{text-align:center}article{margin:10px 0}</style><header>R14 보정 전　/　R15 보정 후</header>''']
def pic(m):
 buf=io.BytesIO();m.save(buf,'PNG')
 return '<img loading="lazy" src="data:image/png;base64,'+base64.b64encode(buf.getvalue()).decode()+'">'
for a,c,angle in [('../r14/near','near','정면'),('oldangle','oblique','사선')]:
 doc.append(f'<details><summary>게임 화면 · {angle} · 1~16층</summary>')
 for f in range(1,17):
  im=Image.new('RGB',(482,112))
  for x,p in [(0,a),(242,c)]:im.paste(Image.open(f'{p}/0-{f}/out.png'),(x,0))
  doc.append(f'<article>{f}층'+pic(im)+'</article>')
 doc.append('</details>')
for l,h,n in [(0,240,'지하묘지'),(240,751,'동굴'),(751,982,'지옥')]:
 doc.append(f'<details><summary>{n} · {h-l}개</summary><main>')
 for i in range(l,h):
  im=Image.new('RGB',(65,80))
  for x,p in [(0,tex),(33,new)]:im.paste(Image.fromarray(pal[p[i].T]),(x,0))
  doc.append(f'<section>#{i:03}'+pic(im)+'</section>')
 doc.append('</main></details>')
Path('R15-Walls.html').write_text(''.join(doc)+'</html>')
