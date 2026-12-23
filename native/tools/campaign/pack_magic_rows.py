"""Select lossless direct magic rows within 28 KB net ROM growth.
A zero compressed size denotes u16 row offsets followed by trimmed pixel rows.
"""
from pathlib import Path
import re,struct,zlib,json,hashlib,ctypes,subprocess
R=Path(__file__).resolve().parents[2]
hp=R/'campaign/magic_codec.h';bp=R/'campaign/magic-pixels.bin';mp=R/'campaign/direct-magic-rows.json'
h=hp.read_text();bank=bp.read_bytes();sha=hashlib.sha256(bank).hexdigest()
final=R/'campaign/native16-hot.json'
if final.exists() and json.loads(final.read_text()).get('magic_sha256')==sha:print('Native16 final tier already current');raise SystemExit

if mp.exists() and json.loads(mp.read_text())['output_sha256']==sha:print('Direct magic rows already current');raise SystemExit
arr=lambda name:list(map(int,re.search(name+r'\[\]=\{([^}]+)',h)[1].split(',')))
offsets=arr('campaignMagicOffsets');sizes=arr('campaignMagicSizes');bounds=arr('campaignMagicBounds')
s=(R/'magic_assets.h').read_text();frames=[list(map(int,re.findall(r'-?\d+',x))) for x in re.findall(r'\{([^{}]+)\}',s.split('magicFrames[]={')[1].split('};')[0])]
subprocess.run(['cc','-shared','-fPIC','-O2',str(R/'campaign/fast_decode.c'),'-o',str(R/'build/magic-pack.so')],check=True)
f=ctypes.CDLL(str(R/'build/magic-pack.so')).campaignFastDecode;f.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p,ctypes.c_uint]
# Measured late-floor cache pressure is dominated by FLARE / FLAREEXP.
clips=[tuple(map(int,re.findall(r'\d+',x))) for x in re.findall(r'\{([^{}]+)\}',s.split('magicClips[]={')[1].split('};')[0])]
priority=set()
for name in ['ART_FLARE','ART_FLAREEXP']:
 first,count,dirs=clips[int(re.search(r'#define '+name+r' (\d+)',s)[1])];priority.update(range(first,first+count*dirs))
candidates=[];blocks={};align=lambda n:(n+3)&~3
for i,((row,w,ht,*_),off,n) in enumerate(zip(frames,offsets,sizes)):
 assert n
 if off in blocks:continue
 src=bank[off:off+(n&32767)]
 if n&32768:
  out=ctypes.create_string_buffer(w*ht);assert f(out,w*ht,src,len(src))==0;raw=out.raw
 else:raw=zlib.decompress(src,-15)
 assert len(raw)==w*ht
 packed=bytearray(2*ht)
 for y in range(ht):
  lo=bounds[row+y]&255;hi=bounds[row+y]>>8;assert 0<=lo<=hi<=w
  assert all(x==255 for x in raw[y*w:y*w+lo]+raw[y*w+hi:(y+1)*w])
  struct.pack_into('<H',packed,2*y,len(packed));packed.extend(raw[y*w+lo:y*w+hi])
 blocks[off]=(src,n)
 if len(packed)<65536:
  cost=align(len(packed))-align(len(src));candidates.append((0 if cost<=0 else 1 if i in priority else 2,cost/max(w*ht,1),off,cost,bytes(packed)))
selected={};growth=0
for _,ratio,off,cost,packed in sorted(candidates):
 if growth+cost>28000:continue
 selected[off]=packed;growth+=cost
payload=bytearray();new={}
for off,(src,n) in blocks.items():
 while len(payload)&3:payload.append(0)
 new[off]=len(payload);payload.extend(selected.get(off,src))
for name,values in [('campaignMagicOffsets',[new[o] for o in offsets]),('campaignMagicSizes',[0 if o in selected else n for o,n in zip(offsets,sizes)])]:h=re.sub('('+name+r'\[\]=\{)[^}]+',lambda m:m[1]+','.join(map(str,values)),h)
assert len(payload)-len(bank)<=28004
report=dict(budget=28000,sources=len(selected),slots=sum(o in selected for o in offsets),before=len(bank),after=len(payload),input_sha256=sha,output_sha256=hashlib.sha256(payload).hexdigest())
hp.write_text(h);bp.write_bytes(payload);mp.write_text(json.dumps(report,indent=2)+'\n')
p=R/'campaign/shared-art-codec.json';reports=json.loads(p.read_text())
for x in reports:
 if x['bank']=='magic':x['bytes']=len(payload);x['sha256']=report['output_sha256']
p.write_text(json.dumps(reports,indent=2)+'\n');print(report)
