"""Port's independent key + at most3 sparse XOR patches, native8bpp sizes.
Only adds transparent margins within each direction/clip; source pixels,
world anchors, feet, palette translations and all animation frames survive.
"""
from pathlib import Path
import re,zlib,ctypes,subprocess,json,struct,hashlib
R=Path(__file__).resolve().parents[2];outdir=R/'build/campaign-pool-v2';outdir.mkdir(exist_ok=True)
subprocess.run(['cc','-shared','-fPIC','-O3',str(R/'tools/campaign/lz77.c'),'-o',str(R/'build/lz77.so')],check=True)
lib=ctypes.CDLL(str(R/'build/lz77.so'));lz=lib.campaign_lz77;lz.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p];lz.restype=ctypes.c_uint
xor=lib.campaign_xor;xor.argtypes=[ctypes.c_void_p,ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p];xor.restype=ctypes.c_uint
h=(R/'campaign/monster_assets.h').read_text();frames=[list(map(int,re.findall(r'-?\d+',s))) for s in re.findall(r'\{([^{}]+)\}',h.split('monsterFrames[]={')[1].split('};')[0])]
sizes=list(map(int,re.search(r'campaignFrameBytes\[\]=\{([^}]+)',h)[1].split(',')));data=(R/'campaign/monster-pixels.bin').read_bytes();original=[zlib.decompress(data[f[0]:f[0]+n],-15) for f,n in zip(frames,sizes)]
raw=original.copy();crops=[[0,0,f[1],f[2]] for f in frames];groups={};limit=int(re.search(r'CAMPAIGN_OLD_FRAMES (\d+)',h)[1]);normalized=0
for first,count,rate in re.findall(r'\{(\d+),(\d+),(\d+)\}',h.split('monsterTypes[]={')[1].split('};')[0]):
 first,count=int(first),int(count)
 if not count:continue
 for d in range(8):groups[first+d*count]=count
for first,count in sorted(groups.items()):
 if first<limit:continue
 fs=frames[first:first+count];left=min(-f[3] for f in fs);top=min(-f[4] for f in fs);right=max(f[1]-f[3] for f in fs);bottom=max(f[2]-f[4] for f in fs);w,hh=right-left,bottom-top
 if w*hh>38400:continue
 for i in range(first,first+count):
  f=frames[i];pixels=bytearray([255])*(w*hh);x=-f[3]-left;y=-f[4]-top
  for row in range(f[2]):pixels[(y+row)*w+x:(y+row)*w+x+f[1]]=raw[i][row*f[1]:(row+1)*f[1]]
  assert bytes(pixels[(y+row)*w+x+col] for row in range(f[2]) for col in range(f[1]))==original[i]
  crops[i]=[x,y,f[1],f[2]];raw[i]=bytes(pixels);frames[i]=[0,w,hh,-left,-top,f[5]-f[3]-left,f[6]-f[4]-top];normalized+=1
bank=bytearray();seen={};depths=[];records=[];payloads=[];kinds=[0,0,0,0];buf=ctypes.create_string_buffer(50000);digest=hashlib.sha256();group_start={i:first for first,count in groups.items() for i in range(first,first+count)}
for i,pixels in enumerate(raw):
 packed=zlib.compress(original[i],9)[2:-4];record=struct.pack('<BBH4H',2,0,len(packed)+8,*crops[i])+packed;depth=0
 for base in range(max(group_start.get(i,i),i-4),i):
  if depths[base]>=3 or frames[base][1:5]!=frames[i][1:5]:continue
  n=xor(pixels,raw[base],len(pixels),buf);delta=buf.raw[:n];patch=struct.pack('<BBHI',1,depths[base]+1,n+4,base)+delta
  if n<=7680:
   packed=zlib.compress(delta,9)[2:-4];cp=struct.pack('<BBHHH',3,depths[base]+1,len(packed)+4,base,n)+packed
   if len(cp)+64<len(patch):patch=cp
  if len(patch)<len(record):record=patch;depth=depths[base]+1
 while len(record)&3:record+=b'\0'
 if record not in seen:seen[record]=len(bank);bank.extend(record)
 frames[i][0]=seen[record];depths.append(depth);records.append(record);payloads.append(len(record));kinds[record[0]]+=1;digest.update(pixels)
 if i%1000==0:print(i,len(bank),kinds,flush=True)
new=re.sub(r'(static const MonsterFrame monsterFrames\[\]=\{).*?(\};)',lambda m:m[1]+','.join('{'+','.join(map(str,f))+'}' for f in frames)+m[2],h,count=1,flags=re.S)
new=re.sub(r'(static const u16 campaignFrameBytes\[\]=\{).*?(\};)',lambda m:m[1]+','.join(map(str,payloads))+m[2],new,count=1,flags=re.S)
new='#define CAMPAIGN_MONSTER_POOL 1\n'+new
(outdir/'monster_assets.h').write_text(new);(outdir/'monster-pixels.bin').write_bytes(bank)
report=dict(bytes=len(bank),prior_bytes=len(data),frames=len(frames),normalized=normalized,keys=kinds[0]+kinds[2],patches=kinds[1]+kinds[3],codecs=kinds,max_depth=max(depths),largest=max(map(len,raw)),pixel_hash=digest.hexdigest(),sha256=hashlib.sha256(bank).hexdigest())
(outdir/'report.json').write_text(json.dumps(report,indent=2));print(report,flush=True)
