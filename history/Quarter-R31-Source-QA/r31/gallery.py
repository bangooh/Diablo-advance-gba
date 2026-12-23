from props import *
import io,base64,csv
def png(p,mask=None):
 v=np.zeros((*p.shape,4),np.uint8);v[:,:,:3]=pal[p];v[:,:,3]=(p!=255)*255
 if mask is not None:v[mask]=[255,75,52,255]
 o=io.BytesIO();Image.fromarray(v).save(o,format='PNG')
 return '<img src="data:image/png;base64,'+base64.b64encode(o.getvalue()).decode()+'">'
def items(b):
 for t,i,a,l,r,p in frames(b):
  if a in idx:yield t,i,a,p
 for t,i,a,p in raw(b):
  if a in idx:yield t,i,a,p
idx={int(row['offset'],16)for row in csv.DictReader(open('edits.csv'))}
s='''<!doctype html><html lang="ko"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>R31 파란 도트와 선 검수</title>
<style>body{font:16px/1.6 system-ui;color:#efefef;background:#13171b;margin:auto;padding:16px;max-width:880px}h1,h2,b{color:#edcb8b}small{color:#a8bcc9}section,details{margin:18px 0}section{border-top:1px solid #39424b;padding-top:12px}summary{cursor:pointer;color:#efcb8f}figure{margin:6px 0;display:grid;grid-template-columns:repeat(3,1fr);gap:3px;text-align:center;color:#bcc9d2;font-size:13px}img{width:100%;display:block;image-rendering:pixelated}figure img{background:#302824}input:checked~section img,input:checked~details img{background:#85888b}label{cursor:pointer}h1{line-height:1.2}</style>
<small>DIABLO QUARTER　0.8.1　/　R30 → R31</small>
<h1>파란 도트와 선 검수</h1>
<p><b>59개 이미지에서 137픽셀을 투명화했습니다.</b> 해골 발밑 48개, 마법 동작 중 떨어진 도트 34개, 우물 2종 52개, 십자가 주변 3개입니다. 가운데 그림의 빨간색은 지운 위치를 보여 주는 표시입니다.</p>
<p>몬스터 17,192프레임과 플레이어 4,080프레임, 소품·효과 이미지 54장을 검사했습니다. 겹치는 압축 데이터는 한 번만 계산했습니다. 게임의 ARM 디코더로 압축 이미지 56개를 확인했고, 나머지 세 장은 원시 픽셀을 대조했습니다.</p>
<p>5×5 범위 안에서 주변 24칸이 모두 투명한 파란 점은 34개에서 0개가 됐습니다. 3×3으로 좁히면 캐릭터·몬스터 294개와 소품·효과 1개가 후보에 남습니다. 가느다란 선을 이루는 후보 픽셀도 910개 남습니다. 활 끝과 번개처럼 의도된 색이 포함돼 일괄 삭제하지 않았습니다. 이 검사는 지정된 청회색 11개를 대상으로 하며 전체 배경과 UI를 포함하지 않습니다.</p>
<input type=checkbox id=bg><label for=bg> 밝은 배경으로 투명 영역 확인</label>'''
seen=set();data=[]
names={0xb89e4:'해골',0x1244fc:'캐릭터 마법 동작',0x1e011c:'십자가',0x1d0630:'우물'}
for (t,i,a,p),(tt,j,aa,q) in zip(items(d),items(Path('r31.gba').read_bytes()),strict=True):
 if a in seen:continue
 seen.add(a);m=p!=q
 panel=f'<section><b>{names[t]} {i}</b>　<small>{m.sum()}픽셀</small><figure> <span>R30</span><span>삭제 위치</span><span>R31</span>'+png(p)+png(p,m)+png(q)+'</figure></section>'
 data.append((t,i,panel))
assert len(data)==59
for t,i in [(0x1d0630,0),(0x1d0630,3),(0xb89e4,3401),(0x1244fc,3990),(0x1e011c,5)]:
 s+=next(v for u,j,v in data if u==t and j==i)
s+='<h2>게임 화면</h2><p>mGBA에서 같은 위치와 시점으로 생성했습니다. 왼쪽이 R30, 오른쪽이 R31입니다.</p>'
for k in [28,31]:
 s+='<img src="data:image/png;base64,'+base64.b64encode(Path(f'w{k}_5.png').read_bytes()).decode()+'">'
for t in (0xb89e4,0x1244fc):
 s+='<details><summary>'+names[t]+' 전체 수정 프레임</summary>'+''.join(v for u,j,v in data if u==t)+'</details>'
Path('../Quarter-R31-Review.html').write_text(s+'</html>')
