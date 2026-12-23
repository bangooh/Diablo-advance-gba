"""Inventory current native animations and conservative per-action trim savings.
Read-only: estimates keep all non-target frames, including legacy references.
"""
from pathlib import Path
import re,json
R=Path(__file__).resolve().parents[2];h=(R/'campaign/monster_assets.h').read_text()
frames=[list(map(int,re.findall(r'-?\d+',s))) for s in re.findall(r'\{([^{}]+)\}',h.split('monsterFrames[]={')[1].split('};')[0])]
sizes=list(map(int,re.search(r'campaignFrameBytes\[\]=\{([^}]+)',h)[1].split(',')))
names={r['kind']:r['name'] for r in json.loads((R/'campaign/monster-catalog.json').read_text())['records']}
clips=[]
for k,t in enumerate(h.split('monsterTypes[]={')[1].split('};')[0].splitlines()):
 prefix=list(map(int,re.findall(r'\d+',t.split('{{')[0])))
 for action,(a,n,rate) in enumerate(re.findall(r'\{(\d+),(\d+),(\d+)\}',t)):
  a,n,rate=map(int,(a,n,rate))
  if n:clips.append(dict(kind=k,action=action,first=a,count=n,rate=rate,impact=prefix[5]-1))
source_bytes={f[0]:n&32767 for f,n in zip(frames,sizes)}
all_offsets={f[0] for f in frames};results=[]
for action,label in enumerate(['stand','walk','attack','hit','death','special']):
 cs=[c for c in clips if c['kind']>=6 and c['action']==action]
 indices={i for c in cs for i in range(c['first'],c['first']+8*c['count'])};offs={frames[i][0] for i in indices}
 maximum=max(c['count'] for c in cs);longest=sorted({names[c['kind']] for c in cs if c['count']==maximum})
 actual=[len({frames[c['first']+d*c['count']+j][0] for j in range(c['count'])}) for c in cs for d in range(8)]
 keep=set(range(len(frames)));affected=set()
 # Estimate only new categories. Union frame protections over shared clips.
 plans={}
 for c in cs:
  n=c['count'];a=c['first'];threshold={0:8,2:16,3:8,5:16}.get(action,999)
  if n<threshold:continue
  selected={round(i*(n-1)/((n+1)//2-1)) for i in range((n+1)//2)}
  selected|={0,n-1}
  if action==2:selected|={j for j in (c['impact']-1,c['impact'],c['impact']+1) if 0<=j<n}
  if action==5 and c['kind']==96:selected|={10,11,12}
  plans.setdefault((a,n),set()).update(selected)
 for (a,n),selected in plans.items():
  for d in range(8):
   affected.update(range(a+d*n,a+(d+1)*n));
 keep-=affected
 for (a,n),selected in plans.items():
  for d in range(8):keep.update(a+d*n+j for j in selected)
 # Any other action sharing a slot prevents its removal.
 for c in clips:
  if c['kind']<6 or c['action']!=action:keep.update(range(c['first'],c['first']+8*c['count']))
 removed=all_offsets-{frames[i][0] for i in keep}
 results.append(dict(action=label,kinds=len(cs),timeline_min=min(c['count'] for c in cs),timeline_max=maximum,unique_pictures_min=min(actual),unique_pictures_max=max(actual),longest=longest,source_blocks=len(offs),compressed_bytes=sum(source_bytes[o] for o in offs),fast_blocks=len({frames[i][0] for i in indices if sizes[i]&32768}),estimated_saved_bytes=sum(source_bytes[o] for o in removed),estimated_removed_blocks=len(removed)))
out=R/'validation-campaign16/20261208/animation-audit';out.mkdir(exist_ok=True);(out/'counts.json').write_text(json.dumps(results,indent=2)+'\n')
for r in results:print(r['action'],r['timeline_min'],r['timeline_max'],'pictures',r['unique_pictures_min'],r['unique_pictures_max'],'KiB',round(r['compressed_bytes']/1024,1),'potentialKiB',round(r['estimated_saved_bytes']/1024,1),'max',','.join(r['longest']))
