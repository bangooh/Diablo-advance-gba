from pathlib import Path
from base64 import b64encode
d=[Path('visual/Quarter-R40-Skills-AutoPotion'),Path('visual/Quarter-R41-NPC-Lamp')]
def tile(n):
 return ''.join('<figure><figcaption>R%d</figcaption><img src="data:image/png;base64,%s"></figure>'%(i+40,b64encode((p/(n+'.png')).read_bytes()).decode()) for i,p in enumerate(d))
html='''<!doctype html><html lang=ko><meta charset=utf-8><meta name=viewport content="width=device-width, initial-scale=1"><title>Quarter R41</title><style>body{max-width:1040px;margin:auto;padding:16px;color:#eee3d3;background:#151419;font:16px system-ui}section{display:grid;grid-template-columns:1fr 1fr;gap:8px}figure{margin:0}img{width:100%;image-rendering:pixelated}h2,figcaption{color:#ebc680;margin:12px 0}button{font:inherit;padding:8px;background:#332f29;color:white;border:1px solid #916b45}</style><h1>Quarter R41</h1><p>mGBA · 240 × 160</p><button onclick="document.body.style.setProperty('--b',this.dataset.b?'1':'1.9');this.dataset.b=this.dataset.b?'':'1'">밝기 확대 / 원래대로</button><style>img{filter:brightness(var(--b,1))}</style>'''
for title,n in [('횃불을 지난 직후','lamp1_-95'),('횃불 앞','lamp1_95'),('NPC 좌우 반전 제거','n0_4'),('NPC 폭 보정 제거','n1_2')]:
 html+='<h2>'+title+'</h2><section>'+tile(n)+'</section>'
Path('r41/Quarter-R41-Review.html').write_text(html+'</html>')
