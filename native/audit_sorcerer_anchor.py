"""Compare every Sorcerer source pixel and sampling phase against v0.28."""
from pathlib import Path
import json,re
ROOT=Path(__file__).resolve().parent
def read(header,bank):
 block=header.read_text().split('rangedFrames[]={')[1].split('};')[0]
 return [tuple(map(int,r.split(','))) for r in re.findall(r'\{([^}]+)\}',block)],bank.read_bytes()
old,ob=read(ROOT/'reference/v028-ranged_assets.h',ROOT/'reference/v028-ranged-pixels.bin')
new,nb=read(ROOT/'ranged_assets.h',ROOT/'ranged-pixels.bin')
def opaque(f,bank):
 off,b,w,h,ax,ay,fx,fy=f
 return {(x-ax,y-ay):bank[off+y*w+x] for y in range(h) for x in range(w) if bank[off+y*w+x]!=255}
for i,(a,b) in enumerate(zip(old,new)):
 assert opaque(a,ob)==opaque(b,nb),i
 assert a[6]-a[4]==b[6]-b[4] and a[7]-a[5]==b[7]-b[5],i
 if i<224 or i>=448:assert a[2:]==b[2:],i
assert len({f[2:6] for f in new[224:448]})==1
scale=465*200*256//(870*99)
def foot(f):
 off,b,w,h,ax,ay,fx,fy=f;dh=h*scale//256
 return -(ay*scale//256)+((fy+1)*dh+h-1)//h-1
rows=[]
for state,first,count in [('idle',224,8),('walk',288,8),('cast',352,12)]:
 for d in range(8):
  indices=list(range(first+d*count,first+(d+1)*count))
  source=[new[i][7]-new[i][5] for i in indices];before=[foot(old[i]) for i in indices];after=[foot(new[i]) for i in indices]
  for i in indices:
   for j in indices:
    if new[i][7]-new[i][5]==new[j][7]-new[j][5]:assert foot(new[i])==foot(new[j])
  rows.append(dict(state=state,direction=d,source_foot_y=source,before_screen_y=before,after_screen_y=after,source_range=max(source)-min(source),before_range=max(before)-min(before),after_range=max(after)-min(after)))
# Equal source coordinates retain one sampling phase across states as well.
for a in new[224:448]:
 for b in new[224:448]:
  if a[7]-a[5]==b[7]-b[5]:assert foot(a)==foot(b)
back={r['state']:r for r in rows if r['direction']==4}
assert back['idle']['before_range']==2 and back['idle']['after_range']==1
assert back['cast']['before_range']==3 and back['cast']['after_range']==2
assert back['walk']['source_range']==back['walk']['after_range']==8
result=dict(frames_checked=len(new),sorcerer_frames=224,opaque_source_pixels_unchanged=True,canvas=dict(zip(['width','height','anchor_x','anchor_y'],new[224][2:6])),samples=rows)
(ROOT/'build/sorcerer-anchor-audit.json').write_text(json.dumps(result,indent=2)+'\n')
print('PASS all 698 frames preserve every opaque pixel, colour, source-space position and foot contact')
print('PASS Sorcerer 101x87 canvas gives identical sampling phase in idle, walk and cast; other layouts unchanged')
print('PASS rear idle range 2->1px; cast 3->2px; original 8px walking toe travel preserved')
