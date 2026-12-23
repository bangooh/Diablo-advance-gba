"""Compare every decoded frame against a pre-optimization bank."""
from pathlib import Path
import re,zlib,json,hashlib,sys
R=Path(__file__).resolve().parents[2];old=Path(sys.argv[1])
def read(root):
 h=(root/'monster_assets.h').read_text();b=(root/'monster-pixels.bin').read_bytes()
 fs=[tuple(map(int,re.findall(r'-?\d+',s))) for s in re.findall(r'\{([^{}]+)\}',h.split('monsterFrames[]={')[1].split('};')[0])]
 sizes=list(map(int,re.search(r'campaignFrameBytes\[\]=\{([^}]+)',h)[1].split(',')))
 return fs,sizes,b
def raw(b,off,n):
 if not n&32768:return zlib.decompress(b[off:off+n],-15)
 s=b[off:off+(n&32767)];assert s[0]==16;length=int.from_bytes(s[1:4],'little');out=bytearray();i=4
 while len(out)<length:
  flags=s[i];i+=1
  for bit in [128,64,32,16,8,4,2,1]:
   if len(out)>=length:break
   if flags&bit:
    a,c=s[i:i+2];i+=2;distance=((a&15)<<8|c)+1
    for j in range((a>>4)+3):out.append(out[-distance])
   else:out.append(s[i]);i+=1
 assert len(out)==length;return bytes(out)
a,an,ab=read(old);b,bn,bb=read(R/'campaign');assert len(a)==len(b)
seen=set();rows=0;digest=hashlib.sha256()
for i,(x,y) in enumerate(zip(a,b)):
 assert x[1:]==y[1:];key=(x[0],y[0])
 if key in seen:continue
 seen.add(key);r=raw(ab,x[0],an[i]);s=raw(bb,y[0],bn[i]);assert r==s,(i,x,y);assert len(s)==y[1]*y[2];digest.update(s)
 w,h=y[1:3];assert w<=255
 for yy in range(h):
  row=s[yy*w:(yy+1)*w];live=[j for j,v in enumerate(row) if v!=255];lo=live[0] if live else w;hi=live[-1]+1 if live else w
  assert all(v==255 for v in row[:lo]) and all(v==255 for v in row[hi:]);rows+=1
result=dict(frames=len(a),unique_pairs=len(seen),rows=rows,identical_pixels=True,decoded_sha256=digest.hexdigest())
(R/'build/region-combat-validation/pixels.json').write_text(json.dumps(result,indent=2));print(result)
