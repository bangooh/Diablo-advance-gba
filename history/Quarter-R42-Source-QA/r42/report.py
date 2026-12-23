import base64,csv,statistics as st
from pathlib import Path
def load(p):
 with open(p) as f:return list(csv.DictReader(f))
def jpg(p):return '<img src="data:image/png;base64,'+base64.b64encode(p.read_bytes()).decode()+'">'
before=load('bench41/R41-samples.csv')
after=load('r42/R42-samples.csv')
assert len(before)==len(after)==194
for a,b in zip(before,after):
 for k in ['floor','mode','seed','x','z','types']:assert a[k]==b[k],(a,b)
def stats(rows,m,n=None):
 s=[r for r in rows if (n==None and r['floor']!='0' or str(n)==r['floor']) and r['mode']==m]
 if not s:return '—'
 return '%.1f / %.1f'%(st.mean(float(r['fps']) for r in s),min(float(r['lowest60fps']) for r in s))
h='''<!doctype html><html lang="ko"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Quarter R42 · 층별 성능</title><style>body{margin:24px auto;max-width:810px;padding:0 12px;background:#111619;color:#eeeae1;font:15px/1.55 system-ui}b{color:#98ddd0}small,summary{color:#edcc94}h1{font-size:26px}table{border-collapse:collapse;width:100%;font-variant-numeric:tabular-nums;text-align:right;font-size:clamp(11px,2.9vw,15px)}td,th{border-bottom:1px solid #404548;padding:7px 2px}td:nth-child(odd){color:#98ddd0}thead{position:sticky;top:0;background:#21282c}th:first-child{text-align:left}section{display:grid;grid-template-columns:1fr 1fr;gap:8px}img{width:100%;image-rendering:pixelated}details{padding:8px 0;border-bottom:1px solid #31373b}summary{cursor:pointer}</style><small>SHOULDER VIEW　/　R42　·　mGBA 0.10.5</small><h1>층별 성능 비교</h1>'''
low=lambda a:min(float(x['lowest60fps']) for x in a)
print('min',low(before),low(after),'averages',[(m,stats(before,m),stats(after,m)) for m in ['walk','fight','clear','idle']])
print('worst',[(x['floor'],x['mode'],x['seed']) for x in after if float(x['lowest60fps'])==low(after)])
print('regressions',[(x['floor'],x['mode'],x['seed'],x['lowest60fps'],y['lowest60fps']) for x,y in zip(before,after) if float(x['lowest60fps'])>float(y['lowest60fps'])][:10])
h+=f'<p>194개 조건의 최저 성능은 <b>{low(before):.2f} → {low(after):.2f} FPS</b>로 {low(after)/low(before):.1f}배가 됐다. 5배 목표는 {5*low(before):.2f} FPS다.</p><p>각 칸은 <b>평균 / 최저</b> FPS다. 던전 평균은 세 가지 맵의 평균이며 최저는 세 맵에서 가장 느린 연속 60 VBlank 구간이다.</p>'
for left,right in [('일반 이동','몬스터 5마리 전투'),('적 제거 이동','정지')]:
 h+=f'<table><thead><tr><th>층</th><th colspan="2">{left}</th><th colspan="2">{right}</th></tr><tr><th></th><th>R41</th><th>R42</th><th>R41</th><th>R42</th></tr></thead>'
 for n in [None,*range(17)]:
  name='던전' if n==None else (n or '마을')
  h+=f'<tr><th>{name}</th>'+''.join('<td>'+stats(v,m,n)+'</td>' for m in (['walk','fight'] if left=='일반 이동' else ['clear','idle']) for v in [before,after])+'</tr>'
 h+='</table><br>'
h+='''<h2>측정 방식과 한계</h2><p>실기 검증 전 시험판이다. 각 조건을 360 VBlank 동안 실행해 게임 내부 렌더링 횟수를 기록했다. 로딩과 메뉴는 제외했다. 워리어 체력은 매 VBlank 70으로 맞췄다. 이동은 전진과 후진 각 180 VBlank, 전투는 같은 종류의 몬스터 5마리를 배치하고 A를 반복 입력했다. 시작 좌표와 몬스터 종류는 두 버전의 기록이 일치했다. 처리 속도에 따라 충돌과 전투 진행이 달라져 이동 거리와 화면은 다를 수 있다.</p><p>이동 중 벽과 지형지물을 직전 화면에서 옮겨 그리므로 가장자리와 가림 경계가 튈 수 있다. 몬스터 원본 프레임의 해상도를 낮추고 2×2 단위로 그린다. 번개는 밝은 점을 추려 표시해 선이 끊겨 보일 수 있다. 화염과 섬광, 산성·마그마 투사체도 작아졌다. 같은 칸에 겹치는 적의 화염, 번개, 산성 웅덩이는 종류별로 한 번 그린다. 정지 평균은 52.0에서 50.5 FPS로 하락했다.</p><h2>동일 조건 화면</h2>'''
for n,s,m in [(5,123457,'walk'),(11,789013,'walk'),(13,123457,'walk'),(9,0,'fight'),(10,123457,'fight'),(14,123457,'fight'),(14,789013,'fight')]:
 h+=f'<details open><summary>{n}층 {"전투" if m=="fight" else "이동"} · {s or 1056808162}</summary><section>'
 for root,rows in [('bench41',before),('r42',after)]:
  row=next(x for x in rows if int(x['floor'])==n and int(x['seed'])==(s or 1056808162) and x['mode']==m)
  h+='<div>'+jpg(Path(root)/str(s)/f'{n:02}-{m}.png')+('R41' if root=='bench41' else 'R42')+' · 최저 %.1f FPS</div>'%float(row['lowest60fps'])
 h+='</section></details>'
Path('r42/Quarter-R42-FPS.html').write_text(h+'</html>')
