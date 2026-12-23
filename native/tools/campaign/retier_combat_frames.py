"""Losslessly add bounded fast combat frames to an existing mixed-codec bank.
Clean rebuilds invoke this once after pack_fast_frames.py. A matching output
hash makes repeated invocations a no-op. Pixels, dimensions and timing stay fixed.
"""
from pathlib import Path
import ctypes,re,zlib,json,subprocess,hashlib
R=Path(__file__).resolve().parents[2]
header=R/'campaign/monster_assets.h';bankfile=R/'campaign/monster-pixels.bin';reportfile=R/'campaign/combat-tier.json'
h=header.read_text();bank=bankfile.read_bytes();before_hash=hashlib.sha256(bank).hexdigest()
if reportfile.exists() and json.loads(reportfile.read_text()).get('output_sha256')==before_hash:
 print('Combat tier already matches bank');raise SystemExit
frames=[list(map(int,re.findall(r'-?\d+',s))) for s in re.findall(r'\{([^{}]+)\}',h.split('monsterFrames[]={')[1].split('};')[0])]
sizes=list(map(int,re.search(r'campaignFrameBytes\[\]=\{([^}]+)',h)[1].split(',')))
types=h.split('monsterTypes[]={')[1].split('};')[0].splitlines();priority={}
for kind,t in enumerate(types):
 for action,(a,n,r) in enumerate(re.findall(r'\{(\d+),(\d+),(\d+)\}',t)):
  if action not in (1,2,3):continue
  # First-floor melee is measured; remaining budget benefits every region.
  rank=(0 if kind in (6,10,14,18,22,30) else 3)+{2:0,3:1,1:2}[action]
  for i in range(int(a),int(a)+8*int(n)):priority[i]=min(priority.get(i,99),rank)
subprocess.run(['cc','-shared','-fPIC','-O3',str(R/'tools/campaign/lz77.c'),'-o',str(R/'build/lz77.so')],check=True)
f=ctypes.CDLL(str(R/'build/lz77.so')).campaign_lz77;f.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p];buf=ctypes.create_string_buffer(50000)
groups={}
for i,(frame,n) in enumerate(zip(frames,sizes)):
 off=frame[0]
 if off not in groups:groups[off]={'payload':bank[off:off+(n&32767)],'fast':bool(n&32768),'rank':99,'raw':frame[1]*frame[2]}
 groups[off]['rank']=min(groups[off]['rank'],priority.get(i,99))
candidates=[]
for off,g in groups.items():
 if g['fast'] or g['rank']==99:continue
 raw=zlib.decompress(g['payload'],-15);assert len(raw)==g['raw']
 n=f(raw,len(raw),buf);assert n<32768
 fast=buf.raw[:n];cost=((n+3)&~3)-((len(g['payload'])+3)&~3)
 candidates.append((g['rank'],cost/len(raw),off,fast,cost))
growth=0;selected=[]
for rank,ratio,off,payload,cost in sorted(candidates):
 if growth+cost>1100000:continue
 growth+=cost;groups[off]['payload']=payload;groups[off]['fast']=True;selected.append(off)
payload=bytearray();offsets={};lengths={}
for off,g in groups.items():
 while len(payload)&3:payload.append(0)
 offsets[off]=len(payload);payload+=g['payload'];lengths[off]=len(g['payload'])|(32768 if g['fast'] else 0)
newsize=[]
for frame in frames:off=frame[0];frame[0]=offsets[off];newsize.append(lengths[off])
h=re.sub(r'(monsterFrames\[\]=\{).*?(\};)',lambda m:m[1]+','.join('{'+','.join(map(str,x))+'}' for x in frames)+m[2],h,count=1,flags=re.S)
h=re.sub(r'(campaignFrameBytes\[\]=\{).*?(\};)',lambda m:m[1]+','.join(map(str,newsize))+m[2],h,count=1,flags=re.S)
header.write_text(h);bankfile.write_bytes(payload)
report=dict(budget=1100000,growth=len(payload)-len(bank),added_sources=len(selected),fast_slots=sum(n>=32768 for n in newsize),total_slots=len(newsize),input_sha256=before_hash,output_sha256=hashlib.sha256(payload).hexdigest())
reportfile.write_text(json.dumps(report,indent=2)+'\n')
catalogfile=R/'campaign/monster-catalog.json'
catalog=json.loads(catalogfile.read_text());catalog.update(bytes=len(payload),sha256=report['output_sha256']);catalogfile.write_text(json.dumps(catalog,indent=2)+'\n')
print(report)
