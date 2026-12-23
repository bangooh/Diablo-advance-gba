"""Select lossless direct-ROM row spans within a fixed 140 KB growth budget.
Run after pack_monster_bounds. Other frames and independent strips are retained.
"""
from pathlib import Path
import re,ctypes,subprocess,struct,json,hashlib
R=Path(__file__).resolve().parents[2];hp=R/'campaign/monster_assets.h';bp=R/'campaign/monster-pixels.bin';rp=R/'campaign/direct-rows.json'
h=hp.read_text();bank=bp.read_bytes();before=hashlib.sha256(bank).hexdigest()
final=R/'campaign/native16-hot.json'
if final.exists() and json.loads(final.read_text()).get('monster_sha256')==before:print('Native16 final tier already current');raise SystemExit

if rp.exists() and json.loads(rp.read_text()).get('output_sha256')==before:print('Direct rows already current');raise SystemExit
# Preserve the downstream measured caster promotion on an unchanged bank.
hot=R/'campaign/caster-hot-frame.json'
if hot.exists() and json.loads(hot.read_text()).get('output_sha256')==before:print('Direct rows with caster promotion already current');raise SystemExit
frames=[list(map(int,re.findall(r'-?\d+',s)))for s in re.findall(r'\{([^{}]+)\}',h.split('monsterFrames[]={')[1].split('};')[0])]
sizes=list(map(int,re.search(r'campaignFrameBytes\[\]=\{([^}]+)',h)[1].split(',')))
subprocess.run(['cc','-shared','-fPIC','-O2',str(R/'campaign/fast_decode.c'),'-o',str(R/'build/direct-pack.so')],check=True)
f=ctypes.CDLL(str(R/'build/direct-pack.so')).campaignFastDecode;f.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p,ctypes.c_uint]
priority={}
# Large knight poses share art across native variants; Diablo attack/hit poses
# are the next priority. These miss-heavy live sets dominate late-floor draws.
for kind,line in enumerate(h.split('monsterTypes[]={')[1].split('};')[0].splitlines()):
 if kind not in (84,96):continue
 for action,(a,n,_) in enumerate(re.findall(r'\{(\d+),(\d+),(\d+)\}',line)):
  if action==4 or (kind==96 and action not in (2,3)):continue
  for i in range(int(a),int(a)+8*int(n)):priority[frames[i][0]]=0 if kind==84 else 1
groups={};units={};candidates=[];align=lambda n:(n+3)&~3
for fr,n in zip(frames,sizes):
 off,w,ht=fr[:3]
 if off in groups:continue
 groups[off]=(n,ht)
 if n:
  units[off]=(w,ht,n,priority.get(off,2))
 else:
  for y in range(0,ht,32):
   bo,bn,rows=struct.unpack_from('<IHH',bank,off+y//32*8)
   rank=min(priority.get(off,2),units.get(bo,(0,0,0,2))[3])
   units[bo]=(w,rows,bn,rank)
for off,(w,ht,n,rank) in units.items():
 if not n&32768:continue
 src=bank[off:off+(n&32767)];length=int.from_bytes(src[1:4],'little');dest=ctypes.create_string_buffer(length)
 assert f(dest,length,src,len(src))==0
 raw=dest.raw;assert length==((w*ht+1)&~1)+2*ht
 bounds=raw[((w*ht+1)&~1):];packed=bytearray(bytes([32])+length.to_bytes(3,'little')+struct.pack('<HH',w,ht)+bounds+bytes(2*ht))
 # Allows the rasterizer to subtract lo without making an out-of-object pointer.
 if len(packed)<w:packed.extend(bytes(w-len(packed)))
 for y in range(ht):
  lo,hi=bounds[2*y:2*y+2];struct.pack_into('<H',packed,8+2*ht+2*y,len(packed));packed.extend(raw[y*w+lo:y*w+hi])
 if len(packed)>=32768:continue
 cost=align(len(packed))-align(n&32767)
 candidates.append((0 if cost<=0 else 1+rank,cost/max(w*ht,1),off,cost,bytes(packed),w*ht))
selected={};growth=0
for rank,ratio,off,cost,packed,pixels in sorted(candidates):
 if growth+cost>140000:continue
 selected[off]=packed;growth+=cost
payload=bytearray();offsets={};chunks={};newlength={}
def append(data):
 while len(payload)&3:payload.append(0)
 off=len(payload);payload.extend(data);return off
for off,(n,ht) in groups.items():
 if not n:
  table=bytearray()
  for y in range(0,ht,32):
   bo,bn,rows=struct.unpack_from('<IHH',bank,off+y//32*8)
   if bo not in chunks:chunks[bo]=append(selected.get(bo,bank[bo:bo+(bn&32767)]))
   if bo in selected:bn=len(selected[bo])|32768
   table.extend(struct.pack('<IHH',chunks[bo],bn,rows))
  offsets[off]=append(table);newlength[off]=0
 else:
  data=selected.get(off,bank[off:off+(n&32767)])
  offsets[off]=append(data);newlength[off]=(len(data)|32768)if off in selected else n
newsize=[]
for fr in frames:off=fr[0];fr[0]=offsets[off];newsize.append(newlength[off])
h=re.sub(r'(monsterFrames\[\]=\{).*?(\};)',lambda m:m[1]+','.join('{'+','.join(map(str,x))+'}'for x in frames)+m[2],h,count=1,flags=re.S)
h=re.sub(r'(campaignFrameBytes\[\]=\{).*?(\};)',lambda m:m[1]+','.join(map(str,newsize))+m[2],h,count=1,flags=re.S)
assert len(payload)-len(bank)<=140004
report=dict(direct_strips=sum(off in selected for off in chunks),budget=140000,sources=len(selected),slots=sum(fr[0] in {offsets[o]for o in selected if o in offsets}for fr in frames),before=len(bank),after=len(payload),input_sha256=before,output_sha256=hashlib.sha256(payload).hexdigest())
hp.write_text(h);bp.write_bytes(payload);rp.write_text(json.dumps(report,indent=2)+'\n')
cp=R/'campaign/monster-catalog.json';cat=json.loads(cp.read_text());cat.update(bytes=len(payload),sha256=report['output_sha256']);cp.write_text(json.dumps(cat,indent=2)+'\n');print(report)
