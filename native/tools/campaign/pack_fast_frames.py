"""Bounded fast-miss tier for the RAM actor cache; preserve every pixel.
Run once after compact_monster_palette.py. High size bit selects Nintendo LZ77.
"""
from pathlib import Path
import ctypes,re,zlib,json,subprocess,hashlib
R=Path(__file__).resolve().parents[2]
h=(R/'campaign/monster_assets.h').read_text();bank=(R/'campaign/monster-pixels.bin').read_bytes()
frames=[list(map(int,re.findall(r'-?\d+',s))) for s in re.findall(r'\{([^{}]+)\}',h.split('monsterFrames[]={')[1].split('};')[0])]
sizes=list(map(int,re.search(r'campaignFrameBytes\[\]=\{([^}]+)',h)[1].split(',')));assert max(sizes)<32768,'Rebuild the lossless source bank before repacking'
subprocess.run(['cc','-shared','-fPIC','-O3',str(R/'tools/campaign/lz77.c'),'-o',str(R/'build/lz77.so')],check=True)
f=ctypes.CDLL(str(R/'build/lz77.so')).campaign_lz77;f.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p];out=ctypes.create_string_buffer(50000)
combat_priority={}
for kind,t in enumerate(h.split("monsterTypes[]={")[1].split("};")[0].splitlines()):
 if kind not in (88,95,96):continue
 for action,(a,n,r) in enumerate(re.findall(r"\{(\d+),(\d+),(\d+)\}",t)):
  if action not in (1,2,5):continue
  rank=(0 if kind==96 else 1 if kind==95 else 2)*3+{2:0,5:1,1:2}[action]
  for i in range(int(a),int(a)+8*int(n)):combat_priority[i]=min(combat_priority.get(i,99),rank)
old=int(re.search(r'CAMPAIGN_OLD_FRAMES (\d+)',h)[1]);priority={}
for t in h.split('monsterTypes[]={')[1].split('};')[0].splitlines():
 for action,(a,n,r) in enumerate(re.findall(r'\{(\d+),(\d+),(\d+)\}',t)):
  for i in range(int(a),int(a)+8*int(n)):priority[i]=min(priority.get(i,9),[0,2,1,3,5,4][action])
groups={}
for i,(frame,n) in enumerate(zip(frames,sizes)):
 off=frame[0]
 if off not in groups:
  raw=zlib.decompress(bank[off:off+n],-15);count=f(raw,len(raw),out);assert count<32768
  groups[off]={'slow':bank[off:off+n],'fast':out.raw[:count],'raw':len(raw),'priority':9,'old':False,'combat':99}
 g=groups[off];g['combat']=min(g['combat'],combat_priority.get(i,99));g['old']|=i<old;g['priority']=min(g['priority'],priority.get(i,9))
# Preserve the original 1.5 MB fast tier before allocating the combat tier.
budget=1500000;growth=0;selected=set()
for off,g in sorted(groups.items(),key=lambda kv:(not kv[1]['old'],kv[1]['priority'],(len(kv[1]['fast'])-len(kv[1]['slow']))/kv[1]['raw'])):
 cost=len(g['fast'])-len(g['slow'])+3
 if growth+cost<=budget:selected.add(off);growth+=cost
# Preserve every previously selected fast frame. Spend only remaining ROM
# headroom on large-caster attack/special/walk clips; no pixel changes.
reduction_report=R/"campaign/animation-reduction.json"
combat_budget=480000+(json.loads(reduction_report.read_text())["saved_bytes"] if reduction_report.exists() else 0)
combat_growth=0;combat_selected=0
for off,g in sorted(groups.items(),key=lambda kv:(kv[1]['combat'],(len(kv[1]['fast'])-len(kv[1]['slow']))/kv[1]['raw'])):
 if off in selected or g['combat']==99:continue
 cost=len(g['fast'])-len(g['slow'])+3
 if combat_growth+cost<=combat_budget:
  selected.add(off);combat_growth+=cost;combat_selected+=1
payload=bytearray();offsets={};lengths={}
for off,g in groups.items():
 fast=off in selected;p=g['fast'] if fast else g['slow']
 while len(payload)&3:payload.append(0)
 offsets[off]=len(payload);payload+=p;lengths[off]=len(p)|(32768 if fast else 0)
newsize=[]
for frame in frames:off=frame[0];frame[0]=offsets[off];newsize.append(lengths[off])
h=re.sub(r'(monsterFrames\[\]=\{).*?(\};)',lambda m:m[1]+','.join('{'+','.join(map(str,x))+'}' for x in frames)+m[2],h,count=1,flags=re.S)
h=re.sub(r'(campaignFrameBytes\[\]=\{).*?(\};)',lambda m:m[1]+','.join(map(str,newsize))+m[2],h,count=1,flags=re.S)
(R/'campaign/monster_assets.h').write_text(h);(R/'campaign/monster-pixels.bin').write_bytes(payload)
catalog=json.loads((R/'campaign/monster-catalog.json').read_text());catalog.update(bytes=len(payload),sha256=hashlib.sha256(payload).hexdigest());(R/'campaign/monster-catalog.json').write_text(json.dumps(catalog,indent=2)+'\n')
report=dict(combat_added= combat_selected,combat_growth_bound=combat_growth,before=len(bank),after=len(payload),growth=len(payload)-len(bank),fast_frames=sum(n>=32768 for n in newsize),all_frames=len(frames),raw_pixel_hash=catalog['source_pixel_hash']);(R/'campaign/fast-frames.json').write_text(json.dumps(report,indent=2)+'\n');print(report)
