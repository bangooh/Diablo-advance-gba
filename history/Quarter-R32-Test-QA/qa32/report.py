from pathlib import Path
import csv,zipfile,base64,hashlib
q=Path('qa32');out=Path('out/continuous')
rows=list(csv.DictReader((q/'continuous.csv').open()))
levels={}
for r in rows:
 l=int(r['floor'])
 if l>0:levels.setdefault(l,[]).append(r)
hp=[int(r['hp']) for r in rows]
drops=sum(x>y for x,y in zip(hp,hp[1:]))
def show(path,label):
 return '<figure><img src="data:image/png;base64,'+base64.b64encode(path.read_bytes()).decode()+'"><figcaption>'+label+'</figcaption></figure>'
html="""<!DOCTYPE html><html lang="ko"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Quarter R32 · 연속 플레이</title><style>body{max-width:1000px;padding:4%;margin:auto;background:#101214;color:#ece5d6;font:16px/1.7 system-ui}h1,h2,strong{color:#f1c482}section{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,290px),1fr));gap:14px}figure{margin:0;background:#222629}img{width:100%;display:block;image-rendering:pixelated}figcaption{padding:10px}p{max-width:820px}small{overflow-wrap:anywhere;color:#bcbbb3}</style><small>DIABLO QUARTER · v0.8.1 · R32 TEST · mGBA</small><h1>전사 4층 출발과 로그 처치 검증</h1>"""
html+=f'<p>전사 세이브를 한 번 불러온 뒤 입력으로 진행했습니다. {len(rows):,}개 입력 구간 종료 시점에서 HP {hp[0]} → {hp[-1]}, 감소 관측 {drops}회. 레벨 상승 시 HP가 증가합니다. 입력 사이의 모든 프레임과 실기 동작은 검증 범위에서 제외했습니다.</p>'
html+=(q/'route.txt').read_text()
html+='<h2>층별 기록</h2><p>각 층을 처음 관측했을 때의 수치입니다. 화면은 해당 층에서 따로 캡처해 수치 기록과 시점이 다를 수 있습니다.</p><section>'
for i in range(4,17):
 if i not in levels:continue
 r=levels[i][0]
 p=q/'first'/('arrival%d.png'%i) if i<16 else out/'floor16.png'
 if i==4:p=q/'first'/'contact.png'
 html+=show(p,f"{i}층 · HP {r['hp']} · 경험치 {int(r['xp']):,}")
html+='</section><h2>퀘스트 경로</h2><section>'
for line in (q/'captions.txt').read_text().splitlines():
 name,label=line.split(' ',1);html+=show((out if (out/(name+'.png')).exists() else Path('out/extra'))/(name+'.png'),label)
html+='''</section><h2>로그 처치 수가 달라 보인 이유</h2><p>R31과 R32 모두 1층 통로에서 동일한 몬스터를 거리별로 8회 배치하고 별도로 8회 연속 배치했습니다. 각 처치마다 로그 경험치가 54 증가했고 연속 8회 결과는 432였습니다. 계단에선 8회 중 7회 마을 이동으로 적 데이터가 사라졌으며 한 번은 적이 살아 있었습니다. 이 8회는 처치로 집계하지 않았습니다.</p>
<p>자연 배치 1층에서도 R31은 사망 전 2마리 처치로 경험치 110, R32는 3마리 처치로 156을 얻었습니다. R32에서 1,304프레임에 적 HP가 0이고 경험치가 46이었으나 시체 순번은 0이었습니다. 1,339프레임 표본에서 순번 1을 확인했습니다. 시체 순번은 사망 처리 이후 정리 순서를 정하는 값이므로 처치 순간의 정확한 카운터로 사용할 수 없습니다.</p>
<section>'''
for name,label in [('stairs','계단 근처 공격 입력 후 마을 이동'),('corridor','계단 밖 단일 처치'),('consecutive','연속 처치 시험의 첫 표본')]:
 html+=show(Path('out/roguer32test.gba')/(name+'.png'),label)
html+='''</section><h2>진단 기준</h2><p>캐릭터별 경험치 주소는 0x02037700 + 직업 번호 × 20입니다. 로그는 0x02037714입니다. 0x0203AA28은 시체 순번입니다. 전투 중 같은 맵인지, 적이 살아 있다가 HP가 0이 됐는지, 해당 직업의 경험치가 변했는지를 함께 확인했습니다. 영구 누적 처치 통계나 모든 스킬별 집계를 보증하지 않습니다.</p><p>R32는 피격 피해 및 전사·로그 고유기 체력 소모를 막고 공통 공격 명중 시 적 HP를 0으로 처리하는 테스트 전용 롬입니다. 명중률과 공격 간격은 그대로입니다. 원본 세이브는 복사해서 사용하세요.</p>'''
html+='<small>R32 SHA-256 · '+hashlib.sha256(Path('r32test.gba').read_bytes()).hexdigest()+'</small></html>'
Path('Quarter-R32-Review.html').write_text(html)
print('samples',len(rows),'hp',hp[0],hp[-1],drops,'floors',list(levels))
