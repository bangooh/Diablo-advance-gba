from pathlib import Path
from PIL import Image
import csv,base64,hashlib,zipfile
p=Path('q29')
rows=list(csv.DictReader((p/'routes.csv').open()))
good=[r for r in rows if int(r['pass'])]
assert len(good)==len({r['name'] for r in good})==40
batch=list(csv.DictReader((p/'batch.csv').open()))
assert len(batch)==93 and all(r['pass']=='True' for r in batch)
names={'town':'마을 성당','water':'오염된 수원 입구','waterout':'오염된 수원 귀환','king':'해골왕 묘실 입구','kingout':'해골왕 묘실 귀환','bone':'뼈의 방 입구','boneout':'뼈의 방 귀환','red':'라자루스 입구','redout':'라자루스 귀환'}
def title(n):return names[n] if n in names else n[2:]+'층 '+('내려가기'if n.startswith('dn')else '올라가기')
def img(f):return 'data:image/png;base64,'+base64.b64encode(f.read_bytes()).decode()
s='''<!doctype html><html lang=ko><meta charset=utf-8><meta name=viewport content="width=device-width,initial-scale=1"><title>R29 · 계단과 퀘스트 출입구</title><style>body{max-width:960px;margin:auto;padding:4vw;background:#141517;color:#eee5d9;font:16px/1.7 system-ui;word-break:keep-all}h1,h2,b,summary{color:#f1c483}details{border-top:1px solid #55483b;padding:12px 0}summary{cursor:pointer}img{width:100%;image-rendering:pixelated}small{color:#c3b6a9}</style><b>QUARTER　/　v0.8.1 P3 R29</b><h1>계단과 퀘스트 출입구</h1><p>입구 앞에 멈춘 뒤 A 버튼으로 이동합니다. A DOWN은 내려가기, A UP은 올라가기, A ENTER는 퀘스트 구역 이동입니다. 다른 메시지가 떠 있으면 안내가 늦어질 수 있습니다. 카메라와 플레이어 사이에 계단이 놓일 때는 가림 처리도 함께 작동합니다.</p><p>mGBA에서 각 출입구 근처에 캐릭터를 배치하고 적을 정리한 다음 방향키를 160프레임 유지하고 A를 눌렀습니다. 40곳마다 이동에 성공한 경로 한 개를 실었습니다. 퀘스트 상태를 지정했고 일반 플레이 완주와 실기 검사는 제외했습니다. 벽에서 출발하는 등 이동이 되지 않은 시도도 routes.csv에 포함했습니다.</p><p>거리의 단위는 타일입니다. 계단 중심이나 퀘스트 판정 지점부터 측정합니다. 위쪽 네 장은 0°부터 135°, 아래쪽은 180°부터 315°까지 45° 간격입니다. 카메라 각도만 바꾸고 좌표가 유지되는지 확인했습니다.</p>'''
for group,heading in [(list(names),'마을과 퀘스트'),(['dn'+str(i)for i in range(1,16)],'내려가는 계단'),(['up'+str(i)for i in range(1,17)],'올라가는 계단')]:
 s+='<h2>'+heading+'</h2>'
 for n in group:
  r=next(r for r in good if r['name']==n)
  d=int(r['actual']);dst=names.get({17:'water',18:'bone',19:'king',20:'red'}.get(d),'마을' if not d else f'{d}층').replace(' 입구','')
  f=p/'gallery'/(n+'.png')
  assert Image.open(f).size==(960,320)
  s+=('<details open>'if n in ('kingout','dn5')else'<details>')+'<summary>'+title(n)+' → '+dst+'</summary><small>접근 거리 %.2f → %.2f</small><img loading="lazy" alt="%s" src="%s"></details>'%(float(r['t0'])/256,float(r['t160'])/256,title(n),img(f))
Path('R29-Entrances.html').write_text(s+'</html>')
print(len(rows),len(good),len(batch))
