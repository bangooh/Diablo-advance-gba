from pathlib import Path
import base64
html="""<!doctype html><html lang=ko><meta charset=utf-8><meta name=viewport content="width=device-width, initial-scale=1"><title>R44 해골 색상 비교</title><style>body{font:16px/1.55 system-ui;color:#ede9df;background:#16171a;max-width:960px;margin:20px auto;padding:0 14px}h1{font-size:24px}h2{font-size:19px}small{color:#d1b582}figure{margin:0 0 12px}section{display:grid;grid-template-columns:1fr 1fr;gap:10px}img{width:100%;image-rendering:pixelated}div{overflow:hidden;aspect-ratio:1.25}div img{width:235%;margin-left:-10%;margin-top:-8%}b{color:#90d7c6}@media(max-width:620px){section{grid-template-columns:1fr}}</style><small>SHOULDER VIEW　/　R44</small><h1>해골 윤곽의 청회색 점 비교</h1><p>같은 입력으로 mGBA에서 재현한 화면이다. 위쪽 두 장면은 왼쪽 해골을 확대했다. 아래에서는 전체 화면을 비교할 수 있다.</p>"""
for k,t,j in [('해골 전사',14,2),('해골 궁수',26,2),('해골 대장',30,2),('해골왕',54,1)]:
 html+='<h2>'+k+'</h2><section>'
 for rom in ['Quarter-R43-StableView','Quarter-R44-Skeleton']:
  data=base64.b64encode((Path('visual')/rom/f'sk{t}-{j}.png').read_bytes()).decode()
  tag='<img src="data:image/png;base64,'+data+'">'
  html+='<figure><figcaption>'+rom.split('-')[1]+'</figcaption>'+('<div>'+tag+'</div>' if t in (14,26) else tag)+'</figure>'
 html+='</section>'
html+='<p>4종을 각 5회 촬영해 좌우 고정 영역에서 파란색 값이 빨간색보다 10 이상, 녹색보다 9 이상 높은 픽셀을 셌다. 20장 합계는 <b>1,712개 → 0개</b>였다. 플레이어 중심부와 HUD는 측정에서 제외했다. 특수 개체의 고유색과 주문 효과는 별도다.</p></html>'
Path('r44/Quarter-R44-Compare.html').write_text(html)
