"""Keep the original stand/death/walk timelines, alias its visual poses to half the images.
Run after lossless palette compaction, before fast-frame packing. Source IDs,
rates, save-state animation positions and final corpse geometry stay unchanged.
Only campaign kinds6+ are changed; legacy six comparison fixtures remain intact.
"""
from pathlib import Path
import re,json,zlib,hashlib
R=Path(__file__).resolve().parents[2]
h=(R/'campaign/monster_assets.h').read_text();bank=(R/'campaign/monster-pixels.bin').read_bytes()
def arr(n):return list(map(int,re.search(n+r'\[\]=\{([^}]+)',h)[1].split(',')))
frames=[list(map(int,re.findall(r'-?\d+',s))) for s in re.findall(r'\{([^{}]+)\}',h.split('monsterFrames[]={')[1].split('};')[0])]
sizes=arr('campaignFrameBytes');esc=arr('campaignFrameEscape');assert max(sizes)<32768
mapping=list(range(len(frames)));clips={};nondeath=set()
for k,t in enumerate(h.split('monsterTypes[]={')[1].split('};')[0].splitlines()):
 for action,(a,n,r) in enumerate(re.findall(r'\{(\d+),(\d+),(\d+)\}',t)):
  a,n=int(a),int(n)
  if action not in (0,1,4):nondeath.update(range(a,a+8*n))
  elif k>=6 and n>=(8 if action==0 else 16):clips[a,n]=action
for a,n in clips:
 keep=[(i*(n-1)+(n//2)//2)//((n+1)//2-1) for i in range((n+1)//2)]
 assert keep[0]==0 and keep[-1]==n-1 and len(set(keep))==len(keep)
 for d in range(8):
  for i in range(n):mapping[a+d*n+i]=a+d*n+min(keep,key=lambda j:abs(i-j))
assert all(mapping[i]==i for i in nondeath)
for a,n in clips:
 for d in range(8):assert mapping[a+d*n]==a+d*n and mapping[a+d*n+n-1]==a+d*n+n-1
newbank=bytearray();offsets={};newframes=[];newsize=[];newesc=[];digest=hashlib.sha256()
for src in mapping:
 frame=frames[src].copy();off=frame[0];blob=bank[off:off+sizes[src]];raw=zlib.decompress(blob,-15);assert len(raw)==frame[1]*frame[2];digest.update(raw)
 if off not in offsets:offsets[off]=len(newbank);newbank+=blob
 frame[0]=offsets[off];newframes.append(frame);newsize.append(sizes[src]);newesc.append(esc[src])
def replace(name,values):
 global h
 h=re.sub(r'('+name+r'\[\]=\{).*?(\};)',lambda m:m[1]+values+m[2],h,count=1,flags=re.S)
replace('monsterFrames',','.join('{'+','.join(map(str,f))+'}' for f in newframes));replace('campaignFrameBytes',','.join(map(str,newsize)));replace('campaignFrameEscape',','.join(map(str,newesc)))
(R/'campaign/monster_assets.h').write_text(h);(R/'campaign/monster-pixels.bin').write_bytes(newbank)
catalog=json.loads((R/'campaign/monster-catalog.json').read_text());catalog.update(bytes=len(newbank),source_pixel_hash=digest.hexdigest(),sha256=hashlib.sha256(newbank).hexdigest());(R/'campaign/monster-catalog.json').write_text(json.dumps(catalog,indent=2)+'\n')
report=dict(before=len(bank),after=len(newbank),saved_bytes=len(bank)-len(newbank),aliased_slots=sum(i!=v for i,v in enumerate(mapping)),clips=[dict(action=clips[a,n],first=a,timeline=n,images=(n+1)//2) for a,n in clips],all_other_actions_unchanged=True,endpoints_unchanged=True,timeline_unchanged=True)
(R/'campaign/animation-reduction.json').write_text(json.dumps(report,indent=2)+'\n');print({k:v for k,v in report.items() if k!='clips'})
