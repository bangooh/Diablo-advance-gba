"""Lossless independently decodable horizontal bands for large live poses.
Run after retier_combat_frames. Byte count zero marks a strip-table frame.
"""
from pathlib import Path
import re,ctypes,subprocess,zlib,json,hashlib,struct
R=Path(__file__).resolve().parents[2];hp=R/'campaign/monster_assets.h';bp=R/'campaign/monster-pixels.bin';rp=R/'campaign/monster-strips.json';h=hp.read_text();bank=bp.read_bytes();sha=hashlib.sha256(bank).hexdigest()
if rp.exists()and json.loads(rp.read_text()).get('output_sha256')==sha:print('Strip bank already current');raise SystemExit
frames=[list(map(int,re.findall(r'-?\d+',s)))for s in re.findall(r'\{([^{}]+)\}',h.split('monsterFrames[]={')[1].split('};')[0])];sizes=list(map(int,re.search(r'campaignFrameBytes\[\]=\{([^}]+)',h)[1].split(',')));assert all(sizes)
death=set()
for line in h.split('monsterTypes[]={')[1].split('};')[0].splitlines():
 anim=re.findall(r'\{(\d+),(\d+),(\d+)\}',line)
 if len(anim)>4:a,n,_=map(int,anim[4]);death.update(range(a,a+8*n))
# A shared death source stays monolithic for floor-projected corpse sampling.
deathsrc={frames[i][0]for i in death}
subprocess.run(['cc','-shared','-fPIC','-O3',str(R/'tools/campaign/lz77.c'),str(R/'tools/campaign/lz11.c'),'-o',str(R/'build/strip-lz.so')],check=True)
f=ctypes.CDLL(str(R/'build/strip-lz.so')).campaign_lz77;f.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p];buf=ctypes.create_string_buffer(50000)
f11=ctypes.CDLL(str(R/'build/strip-lz.so')).campaign_lz11;f11.argtypes=f.argtypes
def raw(off,n):
 s=bank[off:off+(n&32767)]
 if not n&32768:return zlib.decompress(s,-15)
 out=bytearray();length=int.from_bytes(s[1:4],'little');p=4
 while len(out)<length:
  flags=s[p];p+=1
  for bit in (128,64,32,16,8,4,2,1):
   if len(out)>=length:break
   if flags&bit:
    a,b=s[p:p+2];p+=2;d=((a&15)<<8|b)+1
    for _ in range((a>>4)+3):out.append(out[-d])
   else:out.append(s[p]);p+=1
 return bytes(out)
rows=32;groups={};chunks={}
for frame,n in zip(frames,sizes):
 off,w,ht=frame[:3]
 if off in groups:continue
 if w*ht<8192 or off in deathsrc or not n&32768:groups[off]={'mono':bank[off:off+(n&32767)],'n':n};continue
 image=raw(off,n);assert len(image)==w*ht;ids=[]
 for y in range(0,ht,rows):
  height=min(rows,ht-y);data=image[y*w:(y+height)*w];key=(w,height,data)
  if key not in chunks:
   packed=bytearray(data);packed+=bytes(len(packed)&1)
   for yy in range(height):
    row=data[yy*w:(yy+1)*w];live=[x for x,v in enumerate(row)if v!=255];lo=live[0]if live else w;hi=live[-1]+1 if live else w;packed+=struct.pack('<H',lo|(hi<<8))
   packed=bytes(packed);c=zlib.compressobj(9,zlib.DEFLATED,-15);slow=c.compress(packed)+c.flush();nn=f(packed,len(packed),buf);fast=buf.raw[:nn];n11=f11(packed,len(packed),buf)
   if n11<len(fast):fast=buf.raw[:n11]
   chunks[key]={'slow':slow,'fast':fast,'usefast':False,'size':len(data),'priority':bool(n&32768)}
  chunks[key]['priority']|=bool(n&32768);ids.append(key)
 groups[off]={'strips':ids,'original':bank[off:off+(n&32767)],'original_n':n,'rawsize':w*ht}
align=lambda n:(n+3)&~3
# Preserve the fast codec for every selected strip. Leave a whole frame
# unchanged if independent compression cannot fit the fixed ROM budget.
budget=len(bank)+50000
size=sum(align(len(g['mono'] if 'mono'in g else g['original']))for g in groups.values())
used=set();candidates=[(off,g)for off,g in groups.items()if 'strips'in g]
def marginal(g):return len(g['strips'])*8+sum(align(len(chunks[k]['fast']))for k in set(g['strips']) if k not in used)-align(len(g['original']))
remaining=candidates[:];chosen=set()
# Re-evaluate shared strips after each choice; at most 1161 frame sources.
while remaining:
 off,g=min(remaining,key=lambda pair:marginal(pair[1])/pair[1]['rawsize'])
 cost=marginal(g)
 if size+cost>budget:break
 size+=cost;chosen.add(off);used.update(g['strips']);remaining.remove((off,g))
for off,g in candidates:
 if off not in chosen:groups[off]={'mono':g['original'],'n':g['original_n']}
chunks={k:c for k,c in chunks.items()if k in used}
for c in chunks.values():c['usefast']=True
print('selected sources',len(chosen),'of',len(candidates),'size',size,flush=True)
payload=bytearray();offsets={}
for off,g in groups.items():
 while len(payload)&3:payload.append(0)
 offsets[off]=len(payload)
 payload+=g['mono']if 'mono'in g else bytes(len(g['strips'])*8)
for c in chunks.values():
 while len(payload)&3:payload.append(0)
 c['offset']=len(payload);d=c['fast']if c['usefast']else c['slow'];c['n']=len(d)|(32768 if c['usefast']else 0);payload+=d
for off,g in groups.items():
 if 'strips'in g:
  for i,key in enumerate(g['strips']):c=chunks[key];struct.pack_into('<IHH',payload,offsets[off]+8*i,c['offset'],c['n'],key[1])
newsize=[]
for frame,n in zip(frames,sizes):off=frame[0];frame[0]=offsets[off];newsize.append(n if 'mono'in groups[off]else 0)
h=re.sub(r'(monsterFrames\[\]=\{).*?(\};)',lambda m:m[1]+','.join('{'+','.join(map(str,x))+'}'for x in frames)+m[2],h,count=1,flags=re.S)
h=re.sub(r'(campaignFrameBytes\[\]=\{).*?(\};)',lambda m:m[1]+','.join(map(str,newsize))+m[2],h,count=1,flags=re.S)
hp.write_text(h);bp.write_bytes(payload)
report={'rows':rows,'embedded_bounds':True,'threshold':8192,'strip_frames':sum(n==0 for n in newsize),'unique_strips':len(chunks),'fast_strips':sum(c['usefast']for c in chunks.values()),'before':len(bank),'after':len(payload),'input_sha256':sha,'output_sha256':hashlib.sha256(payload).hexdigest()};rp.write_text(json.dumps(report,indent=2)+'\n')
catp=R/'campaign/monster-catalog.json';cat=json.loads(catp.read_text());cat.update(bytes=len(payload),sha256=report['output_sha256']);catp.write_text(json.dumps(cat,indent=2)+'\n');print(report)
