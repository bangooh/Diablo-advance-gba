# coding: utf-8
from pathlib import Path
import base64
def uri(path):return 'data:image/png;base64,'+base64.b64encode(path.read_bytes()).decode()
html="""<!doctype html><html lang=ko><meta charset=utf-8><meta name=viewport content="width=device-width, initial-scale=1"><title>Quarter R45</title><style>body{font:16px/1.6 system-ui;color:#ede9df;background:#16171a;max-width:1000px;margin:20px auto;padding:0 14px}h1{font-size:24px}h2{font-size:19px}small{color:#d1b582}figure{margin:0 0 12px}section{display:grid;grid-template-columns:1fr 1fr;gap:10px}img,audio{width:100%;image-rendering:pixelated}div{overflow:hidden;aspect-ratio:1.25}div img{width:235%;margin-left:-10%;margin-top:-8%}b{color:#90d7c6}article{display:grid;grid-template-columns:repeat(auto-fit,minmax(180px,1fr));gap:8px}summary{cursor:pointer;color:#d1b582}@media(max-width:620px){section{grid-template-columns:1fr}}</style><small>SHOULDER VIEW　/　R45　·　mGBA</small><h1>파란 점과 몬스터 공격음 비교</h1><p>일반 공격 동작이 시작될 때 효과음을 한 번 재생한다. 아래 녹음은 해골 전사, 해골 궁수, 좀비, 해골왕, 카운슬러 순이다. 마지막에는 배경음을 켜고 해골 전사와 전투했다.</p>"""
html+='<audio controls src="data:audio/mpeg;base64,'+base64.b64encode(Path('r45/Quarter-R45-Attacks.mp3').read_bytes()).decode()+'"></audio>'
html+='<p>마을과 던전의 공용 색상표를 조정해 장비나 옷의 푸른 기운도 줄었다. 하단 마나 구슬의 색상표는 그대로다. 해골 4종의 좌우 영역 20장에서는 파란색 후보가 <b>1,712 → 0픽셀</b>로 줄었다.</p>'
dirs=[Path('visual')/name for name in ['Quarter-R43-StableView','Quarter-R45-Visual-Audio']]
for title,name in [('해골 전사 확대','sk14-2'),('해골 궁수 확대','sk26-2'),('해골 대장','sk30-2'),('해골왕','sk54-1'),('마을','smith'),('횃불','a0_0_3'),('14층','789013/14-fight'),('16층','0/16-fight')]:
 html+='<h2>'+title+'</h2><section>'
 for r,d in zip([43,45],dirs):
  path=(Path('r'+str(r)) if '/' in name else d)/(name+'.png')
  tag='<img src="'+uri(path)+'">'
  html+=f'<figure><figcaption>R{r}</figcaption>'+('<div>'+tag+'</div>' if '확대' in title else tag)+'</figure>'
 html+='</section>'
html+='<p>같은 조작으로 촬영했으며 동작 시점에 따라 위치 차이가 있다. 240×160 화면의 상단 107행에서 B−R ≥ 10, B−G ≥ 9인 픽셀을 집계했다. 마을과 16개 층의 198장 합계는 132,372 → 0픽셀이다. 본래 푸른 색도 포함하는 수치다. 모든 주문과 애니메이션 프레임을 개별 검수한 것은 아니다.</p><details><summary>일반 공격 상태로 설정한 몬스터 243개 타입 보기</summary><article>'
for t in range(6,249):html+=f'<figure><figcaption>#{t}</figcaption><img loading=lazy src="'+uri(dirs[1]/f'actor{t}.png')+'"></figure>'
Path('r45/Quarter-R45-Review.html').write_text(html+'</article></details></html>')
