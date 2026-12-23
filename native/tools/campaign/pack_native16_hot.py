"""Lossless late-floor tier: promote residual DEFLATE and hot magic rows.
Uses a 124,928-byte growth budget. Initially funded by reciprocal-table
reconstruction; the staged-town revision funds it from removed town billboards.
Existing fast frames are preserved (optional lossless LZ10 compaction).
Run after pack_magic_rows; all changed sources round-trip through runtime codec.
"""
from pathlib import Path
import re,struct,ctypes,subprocess,json,hashlib,zlib
R=Path(__file__).resolve().parents[2];report=R/'campaign/native16-hot.json'
sha=lambda b:hashlib.sha256(b).hexdigest()
mb=R/'campaign/monster-pixels.bin';mh=R/'campaign/monster_assets.h';gb=R/'campaign/magic-pixels.bin';gh=R/'campaign/magic_codec.h'
bank=mb.read_bytes();magic=gb.read_bytes()
if report.exists():
 old=json.loads(report.read_text())
 if old['monster_sha256']==sha(bank) and old['magic_sha256']==sha(magic):print('Native16 hot tier current');raise SystemExit
 downstream=R/'campaign/latency-frames.json'
 if downstream.exists():
  tier=json.loads(downstream.read_text())
  if tier.get('input_sha256')==old['monster_sha256'] and tier.get('sha256')==sha(bank) and old['magic_sha256']==sha(magic):
   print('Native16 hot tier current, including downstream latency frames');raise SystemExit
 boss=R/'campaign/boss-frames.json'
 if downstream.exists() and boss.exists():
  tier=json.loads(downstream.read_text());final=json.loads(boss.read_text())
  if tier.get('input_sha256')==old['monster_sha256'] and final.get('input_sha256')==tier.get('sha256') and final.get('sha256')==sha(bank) and old['magic_sha256']==sha(magic):
   print('Native16 tier current, including downstream boss frames');raise SystemExit
h=mh.read_text();g=gh.read_text();arr=lambda text,name:list(map(int,re.search(name+r'\[\]=\{([^}]+)',text)[1].split(',')))
frames=[list(map(int,re.findall(r'-?\d+',s)))for s in re.findall(r'\{([^{}]+)\}',h.split('monsterFrames[]={')[1].split('};')[0])];sizes=arr(h,'campaignFrameBytes')
subprocess.run(['cc','-shared','-fPIC','-O3',str(R/'tools/campaign/lz11.c'),str(R/'campaign/fast_decode.c'),'-o',str(R/'build/native16-codec.so')],check=True)
lib=ctypes.CDLL(str(R/'build/native16-codec.so'));enc=lib.campaign_lz11;enc.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p];dec=lib.campaignFastDecode;dec.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p,ctypes.c_uint];out=ctypes.create_string_buffer(65536)
def raw(src,n):
 if not n&32768:return zlib.decompress(src,-15)
 length=int.from_bytes(src[1:4],'little');b=ctypes.create_string_buffer(length);assert dec(b,length,src,len(src))==0;return b.raw
def encode(data):
 assert len(data)<=38400
 n=enc(data,len(data),out);p=out.raw[:n];assert n<32768
 assert raw(p,n|32768)==data
 return p
align=lambda n:(n+3)&~3
units={};tables={};monodims={}
for (o,w,ht,*_),n in zip(frames,sizes):
 if n:units[o]=n;monodims[o]=(w,ht)
 else:
  tables[o]=[struct.unpack_from('<IHH',bank,o+y//32*8) for y in range(0,ht,32)]
  for bo,bn,rows in tables[o]:units[bo]=bn
new={};saved=0;compacted=0
for o,n in units.items():
 src=bank[o:o+(n&32767)];p=src;nn=n
 if n&32768 and src[0]==16:
  candidate=encode(raw(src,n))
  if len(candidate)<align(len(src)):p=candidate;nn=len(p)|32768;saved+=align(len(src))-align(len(p));compacted+=1
 new[o]=(p,nn)
print('LZ11 savings',saved,'sources',compacted,flush=True)
# Every residual compressed source referenced by late-floor types, not just
# one measured pose. All directions/actions retained; no animation changes.
hot=set()
for kind,line in enumerate(h.split('monsterTypes[]={')[1].split('};')[0].splitlines()):
 if kind not in (84,87,95,96):continue
 for a,n,_ in re.findall(r'\{(\d+),(\d+),(\d+)\}',line):
  for i in range(int(a),int(a)+8*int(n)):
   o=frames[i][0];hot.update([x[0] for x in tables[o]] if o in tables else [o])
# Retain headroom for code growth. Convert hot slow sources in cost order.
candidates=[]
for o in hot:
 p,n=new[o]
 if not n&32768:
  data=raw(p,n)
  if o in monodims:
   w,ht=monodims[o];assert len(data)==w*ht
   bounded=bytearray(data);bounded.extend(bytes(len(data)&1))
   for y in range(ht):
    live=[x for x in range(w) if data[y*w+x]!=255];lo=live[0] if live else w;hi=live[-1]+1 if live else w;bounded.extend(bytes([lo,hi]))
   data=bytes(bounded)
  candidate=encode(data);cost=align(len(candidate))-align(len(p));candidates.append((cost,o,candidate))
prior=json.loads((R/'tools/campaign/native16-hot-priority.json').read_text())
assert sha(bank)==prior['monster_sha256'],'Regenerate priority offsets for a changed upstream bank'
weights={int(k):v for k,v in prior['decode_counts'].items()}
promoted=0;spent=0
for cost,o,p in sorted(candidates,key=lambda x:(x[1] not in weights,-weights.get(x[1],0)/max(x[0],1),x[0],x[1])):
 if spent+cost>saved+124928-70000-4096:continue
 new[o]=(p,len(p)|32768);spent+=cost;promoted+=1
payload=bytearray();locations={};dedup={}
def append(p):
 while len(payload)&3:payload.append(0)
 at=len(payload);payload.extend(p);return at
for o,(p,n) in new.items():
 key=(n,p)
 if key not in dedup:dedup[key]=append(p)
 locations[o]=dedup[key]
for o,rows in tables.items():locations[o]=append(b''.join(struct.pack('<IHH',locations[bo],new[bo][1],r) for bo,bn,r in rows))
for i,fr in enumerate(frames):
 o=fr[0];fr[0]=locations[o]
 if sizes[i]:sizes[i]=new[o][1]
h=re.sub(r'(monsterFrames\[\]=\{).*?(\};)',lambda m:m[1]+','.join('{'+','.join(map(str,x))+'}'for x in frames)+m[2],h,count=1,flags=re.S)
h=re.sub(r'(campaignFrameBytes\[\]=\{)[^}]+',lambda m:m[1]+','.join(map(str,sizes)),h)
remaining=len(bank)-len(payload)+124928-4096
# Hot magic direct rows remove both decode and shared-cache allocation.
s=(R/'magic_assets.h').read_text();mf=[list(map(int,re.findall(r'-?\d+',x)))for x in re.findall(r'\{([^{}]+)\}',s.split('magicFrames[]={')[1].split('};')[0])];clips=[list(map(int,re.findall(r'\d+',x)))for x in re.findall(r'\{([^{}]+)\}',s.split('magicClips[]={')[1].split('};')[0])]
mo=arr(g,'campaignMagicOffsets');ms=arr(g,'campaignMagicSizes');bounds=arr(g,'campaignMagicBounds');target=set()
for name in ['ART_BIGEXP','ART_BLUEXFR','ART_BLUEXBK']:
 a,n,d=clips[int(re.search(r'#define '+name+r' (\d+)',s)[1])];target.update(mo[a:a+n*d])
# Existing direct row length follows its last row offset + trimmed row length.
blocks={};chosen=0;magicgrowth=0
for (row,w,ht,*_),o,n in zip(mf,mo,ms):
 if o in blocks:continue
 if not n:
  length=struct.unpack_from('<H',magic,o+2*(ht-1))[0]+(bounds[row+ht-1]>>8)-(bounds[row+ht-1]&255);blocks[o]=(magic[o:o+length],0);continue
 p=magic[o:o+(n&32767)]
 if o in target:
  data=raw(p,n);packed=bytearray(2*ht)
  for y in range(ht):
   lo=bounds[row+y]&255;hi=bounds[row+y]>>8;assert all(v==255 for v in data[y*w:y*w+lo]+data[y*w+hi:(y+1)*w]);struct.pack_into('<H',packed,2*y,len(packed));packed.extend(data[y*w+lo:y*w+hi])
  check=bytearray([255])*(w*ht)
  for y in range(ht):
   lo=bounds[row+y]&255;hi=bounds[row+y]>>8;at=struct.unpack_from('<H',packed,2*y)[0];check[y*w+lo:y*w+hi]=packed[at:at+hi-lo]
  assert check==data
  cost=align(len(packed))-align(len(p))
  if magicgrowth+cost<=remaining:p=bytes(packed);n=0;magicgrowth+=cost;chosen+=1
 blocks[o]=(p,n)
mp=bytearray();ml={}
for o,(p,n) in blocks.items():
 while len(mp)&3:mp.append(0)
 ml[o]=len(mp);mp.extend(p)
for name,vals in [('campaignMagicOffsets',[ml[o] for o in mo]),('campaignMagicSizes',[blocks[o][1] for o in mo])]:g=re.sub('('+name+r'\[\]=\{)[^}]+',lambda m:m[1]+','.join(map(str,vals)),g)
assert len(payload)+len(mp)<=len(bank)+len(magic)+124928-3000
r=dict(compacted_sources=compacted,lz11_saved=saved,promoted_monster_sources=promoted,monster_promotion_cost=spent,direct_magic_sources=chosen,magic_growth=len(mp)-len(magic),monster_growth=len(payload)-len(bank),monster_sha256=sha(payload),magic_sha256=sha(mp),input_monster_sha256=sha(bank),input_magic_sha256=sha(magic))
mb.write_bytes(payload);mh.write_text(h);gb.write_bytes(mp);gh.write_text(g);report.write_text(json.dumps(r,indent=2)+'\n')
catp=R/'campaign/monster-catalog.json';cat=json.loads(catp.read_text());cat.update(bytes=len(payload),sha256=sha(payload));catp.write_text(json.dumps(cat,indent=2)+'\n')
p=R/'campaign/shared-art-codec.json';cats=json.loads(p.read_text())
for cat in cats:
 if cat['bank']=='magic':cat.update(bytes=len(mp),sha256=sha(mp))
p.write_text(json.dumps(cats,indent=2)+'\n');print(r)
