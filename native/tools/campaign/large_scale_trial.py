"""Generate reversible large-monster size trials from a frozen mixed-codec bank.
Usage: large_scale_trial.py PERCENT BASELINE_DIR. Does not change catalogue/tier metadata.
"""
from pathlib import Path
import re,json,zlib,ctypes,subprocess,sys,statistics,hashlib
R=Path(__file__).resolve().parents[2];percent=int(sys.argv[1]);base=Path(sys.argv[2]);assert percent in (80,85,90,100)
h=(base/'monster_assets.h').read_text();bank=(base/'monster-pixels.bin').read_bytes()
frames=[list(map(int,re.findall(r'-?\d+',s)))for s in re.findall(r'\{([^{}]+)\}',h.split('monsterFrames[]={')[1].split('};')[0])]
sizes=list(map(int,re.search(r'campaignFrameBytes\[\]=\{([^}]+)',h)[1].split(',')))
types=h.split('monsterTypes[]={')[1].split('};')[0].splitlines();selected=set();kinds=[];ranges={}
for kind,t in enumerate(types):
 anim=[tuple(map(int,a))for a in re.findall(r'\{(\d+),(\d+),(\d+)\}',t)];ranges[kind]={i for a,n,r in anim for i in range(a,a+8*n)}
 if kind<6 or not anim:continue
 a,n,_=anim[0]
 if statistics.median(frames[i][1]*frames[i][2]for i in range(a,a+8*n))>=6000:kinds.append(kind);selected|=ranges[kind]
# Shared animations must not silently resize an unselected kind.
shared=[k for k,rr in ranges.items() if k not in kinds and rr&selected];assert not shared,shared
subprocess.run(['cc','-shared','-fPIC','-O3',str(R/'tools/campaign/lz77.c'),'-o',str(R/'build/scale-lz77.so')],check=True)
f=ctypes.CDLL(str(R/'build/scale-lz77.so')).campaign_lz77;f.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p];buf=ctypes.create_string_buffer(50000)
def decode(off,n):
 s=bank[off:off+(n&32767)]
 if not n&32768:return zlib.decompress(s,-15)
 assert s[0]==16;length=int.from_bytes(s[1:4],'little');out=bytearray();i=4
 while len(out)<length:
  flags=s[i];i+=1
  for bit in (128,64,32,16,8,4,2,1):
   if len(out)>=length:break
   if flags&bit:
    a,b=s[i:i+2];i+=2;d=((a&15)<<8|b)+1
    for _ in range((a>>4)+3):out.append(out[-d])
   else:out.append(s[i]);i+=1
 return bytes(out)
payload=bytearray();cache={};out_sizes=[];raw_before=raw_after=changed=0
for i,(frame,n) in enumerate(zip(frames,sizes)):
 off,w,ht,*anchors=frame;shrink=i in selected and percent!=100;key=(off,n,w,ht,shrink)
 if key not in cache:
  if shrink:
   raw=decode(off,n);assert len(raw)==w*ht
   nw=max(1,(w*percent+50)//100);nh=max(1,(ht*percent+50)//100)
   xs=[min(w-1,(2*x+1)*w//(2*nw))for x in range(nw)];ys=[min(ht-1,(2*y+1)*ht//(2*nh))for y in range(nh)]
   scaled=bytes(raw[y*w+x]for y in ys for x in xs)
   if n&32768:count=f(scaled,len(scaled),buf);data=buf.raw[:count]
   else:c=zlib.compressobj(9,zlib.DEFLATED,-15);data=c.compress(scaled)+c.flush()
   raw_before+=len(raw);raw_after+=len(scaled);changed+=1
  else:nw,nh=w,ht;data=bank[off:off+(n&32767)]
  while len(payload)&3:payload.append(0)
  assert len(data)<32768;cache[key]=(len(payload),len(data)|(n&32768),nw,nh);payload+=data
 newoff,ns,nw,nh=cache[key];frame[0:3]=newoff,nw,nh
 if shrink:frame[3:]=[(v*percent+50)//100 for v in anchors]
 out_sizes.append(ns)
h=re.sub(r'(monsterFrames\[\]=\{).*?(\};)',lambda m:m[1]+','.join('{'+','.join(map(str,x))+'}'for x in frames)+m[2],h,count=1,flags=re.S)
h=re.sub(r'(campaignFrameBytes\[\]=\{).*?(\};)',lambda m:m[1]+','.join(map(str,out_sizes))+m[2],h,count=1,flags=re.S)
(R/'campaign/monster_assets.h').write_text(h);(R/'campaign/monster-pixels.bin').write_bytes(payload)
main=(base/'main.c').read_text();predicate='||'.join('m->type=='+str(k) for k in kinds)
old='divi(7*scale,256));return;}'
assert main.count(old)==1
if percent!=100:main=main.replace(old,f'divi(7*scale*(({predicate})?{percent}:100),25600));return;}}')
(R/'main.c').write_text(main)
report={'percent':percent,'kinds':kinds,'changed_unique_frames':changed,'raw_before':raw_before,'raw_after':raw_after,'bank_bytes':len(payload),'bank_sha256':hashlib.sha256(payload).hexdigest(),'resampling':'center-sampled nearest neighbor; rounded anchors; matching shadow radius','selection':'native kind median idle frame area >=6000 pixels'}
(R/f'build/large-scale-trials/{percent}.json').write_text(json.dumps(report,indent=2)+'\n');print(report)
