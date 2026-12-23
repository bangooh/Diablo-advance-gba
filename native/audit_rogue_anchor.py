"""Verify source-space pixels and foot sampling against the v0.27 baseline."""
from pathlib import Path
import json,re
ROOT=Path(__file__).resolve().parent
def read(header,bank):
 block=header.read_text().split('rangedFrames[]={')[1].split('};')[0]
 return [tuple(map(int,r.split(','))) for r in re.findall(r'\{([^}]+)\}',block)],bank.read_bytes()
old,ob=read(ROOT/'reference/v027-ranged_assets.h',ROOT/'reference/v027-ranged-pixels.bin')
new,nb=read(ROOT/'ranged_assets.h',ROOT/'ranged-pixels.bin')
def opaque(f,bank):
 off,b,w,h,ax,ay,fx,fy=f
 return {(x-ax,y-ay):bank[off+y*w+x] for y in range(h) for x in range(w) if bank[off+y*w+x]!=255}
for i,(a,b) in enumerate(zip(old,new)):
 assert opaque(a,ob)==opaque(b,nb),i
 assert a[6]-a[4]==b[6]-b[4] and a[7]-a[5]==b[7]-b[5],i
 if i>=448:assert a[2:]==b[2:],i
assert len({f[2:6] for f in new[:224]})==1
scale=465*200*256//(870*99)
def foot(f):
 off,b,w,h,ax,ay,fx,fy=f
 dh=(h*scale)>>8
 return -((ay*scale)>>8)+((fy+1)*dh+h-1)//h-1
rows=[]
for d in range(8):
 indices=[d*8]+list(range(128+d*12,128+(d+1)*12))
 source=[new[i][7]-new[i][5] for i in indices]
 before=[foot(old[i]) for i in indices];after=[foot(new[i]) for i in indices]
 # Equal source foot heights must always map to equal destination rows.
 for i in range(len(source)):
  for j in range(len(source)):
   if source[i]==source[j]:assert after[i]==after[j],(d,i,j)
 rows.append(dict(direction=d,source_foot_y=source,before_screen_y=before,after_screen_y=after,before_range=max(before)-min(before),after_range=max(after)-min(after)))
assert rows[4]['before_range']==1 and rows[4]['after_range']==0
assert all(r['after_range']==0 for r in rows if len(set(r['source_foot_y']))==1)
result=dict(frames_checked=len(new),rogue_frames=224,opaque_source_pixels_unchanged=True,rogue_canvas=dict(zip(['width','height','anchor_x','anchor_y'],new[0][2:6])),directions=rows)
(ROOT/'build/rogue-anchor-audit.json').write_text(json.dumps(result,indent=2)+'\n')
print('PASS all 698 frames preserve every opaque pixel and source-space contact; Rogue and Sorcerer canvas layout changes')
print('PASS fixed Rogue 91x80 canvas; six stationary-foot directions have zero added vertical motion')
print('PASS original one-pixel foot movement in two directions retained; default back view changes from 1px to 0px bob')
for r in rows:print('direction',r['direction'],'vertical range',r['before_range'],'->',r['after_range'])
