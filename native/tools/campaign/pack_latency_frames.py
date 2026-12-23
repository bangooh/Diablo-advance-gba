"""Lossless promotion of measured slow frames within the fixed 32 MiB budget.
Run after pack_native16_hot.py. No sprite dimensions, palettes or frames change.
"""
from pathlib import Path
import re,struct,ctypes,subprocess,json,hashlib,zlib
R=Path(__file__).resolve().parents[2];bankpath=R/'campaign/monster-pixels.bin';headpath=R/'campaign/monster_assets.h';report=R/'campaign/latency-frames.json'
sha=lambda b:hashlib.sha256(b).hexdigest()
bank=bankpath.read_bytes();h=headpath.read_text()
if report.exists() and json.loads(report.read_text())['sha256']==sha(bank):
 print('Latency frame tier current');raise SystemExit
downstream=R/'campaign/boss-frames.json'
if report.exists() and downstream.exists():
 tier=json.loads(downstream.read_text());old=json.loads(report.read_text())
 if tier.get('input_sha256')==old['sha256'] and tier.get('sha256')==sha(bank):
  print('Latency tier current, including downstream boss frames');raise SystemExit
priority=json.loads((R/'tools/campaign/latency-priority.json').read_text());assert priority['input_sha256']==sha(bank),'Regenerate latency priorities for changed upstream art'
frames=[list(map(int,re.findall(r'-?\d+',s)))for s in re.findall(r'\{([^{}]+)\}',h.split('monsterFrames[]={')[1].split('};')[0])]
sizes=list(map(int,re.search(r'campaignFrameBytes\[\]=\{([^}]+)',h)[1].split(',')))
units={};tables={};mono={}
for (o,w,ht,*_),n in zip(frames,sizes):
 if n:units[o]=n;mono[o]=(w,ht)
 else:
  tables[o]=[struct.unpack_from('<IHH',bank,o+y//32*8) for y in range(0,ht,32)]
  for bo,bn,rows in tables[o]:units[bo]=bn
subprocess.run(['cc','-shared','-fPIC','-O3',str(R/'tools/campaign/lz11.c'),str(R/'campaign/fast_decode.c'),'-o',str(R/'build/latency-codec.so')],check=True)
lib=ctypes.CDLL(str(R/'build/latency-codec.so'));enc=lib.campaign_lz11;enc.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p];dec=lib.campaignFastDecode;dec.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p,ctypes.c_uint]
out=ctypes.create_string_buffer(65536);align=lambda n:(n+3)&~3
death=set()
for line in h.split('monsterTypes[]={')[1].split('};')[0].splitlines():
 anim=re.findall(r'\{(\d+),(\d+),(\d+)\}',line)
 if len(anim)>4:
  a,n,_=map(int,anim[4]);death.update(frames[i][0]for i in range(a,a+8*n))
strip_units={bo for rows in tables.values()for bo,bn,rows in rows}
replacements={};split={};spent=0;selected=[];weights={int(k):v for k,v in priority['weights'].items()}
candidates=[]
for o,weight in weights.items():
 n=units.get(o,0)
 if not n or n&32768:continue
 raw=zlib.decompress(bank[o:o+n],-15);data=bytearray(raw)
 if o in mono:
  w,ht=mono[o];assert len(raw)==w*ht;data.extend(bytes(len(data)&1))
  for y in range(ht):
   live=[x for x in range(w) if raw[y*w+x]!=255];lo=live[0] if live else w;hi=live[-1]+1 if live else w;data.extend(bytes([lo,hi]))
 data=bytes(data);assert len(data)<=38400
 length=enc(data,len(data),out);p=out.raw[:length];check=ctypes.create_string_buffer(len(data));assert dec(check,len(data),p,length)==0 and check.raw==data
 parts=None
 if o in mono and o not in death and o not in strip_units and mono[o][0]*mono[o][1]>=8192 and weight>=1:
  w,ht=mono[o];parts=[]
  for y in range(0,ht,32):
   rows=min(32,ht-y);chunk=bytearray(raw[y*w:(y+rows)*w]);chunk.extend(bytes(len(chunk)&1))
   for yy in range(rows):
    live=[x for x in range(w) if raw[(y+yy)*w+x]!=255];chunk.extend(bytes([live[0] if live else w,live[-1]+1 if live else w]))
   chunk=bytes(chunk);clen=enc(chunk,len(chunk),out);cp=out.raw[:clen];check=ctypes.create_string_buffer(len(chunk));assert dec(check,len(chunk),cp,clen)==0 and check.raw==chunk
   parts.append((cp,clen|32768,rows))
 cost=(8*len(parts)+sum(align(len(q[0]))for q in parts) if parts else align(length))-align(n)
 candidates.append((weight*len(raw)/max(cost,1),o,cost,p,len(data),parts))
for score,o,cost,p,size,parts in sorted(candidates,reverse=True):
 if spent+cost>priority['budget']:continue
 assert len(p)<32768
 if parts:split[o]=parts
 else:replacements[o]=(p,len(p)|32768)
 spent+=cost;selected.append(dict(offset=o,growth=cost,decoded_bytes=size,weight=weights[o],strip_rows=[q[2]for q in parts]if parts else []))
payload=bytearray();locations={};newsize={};dedup={}
def append(data):
 while len(payload)&3:payload.append(0)
 at=len(payload);payload.extend(data);return at
for o,n in units.items():
 if o in split:continue
 p,nn=replacements.get(o,(bank[o:o+(n&32767)],n));key=(nn,p)
 if key not in dedup:dedup[key]=append(p)
 locations[o]=dedup[key];newsize[o]=nn
for o,parts in split.items():
 records=[]
 for p,n,rows in parts:
  key=(n,p)
  if key not in dedup:dedup[key]=append(p)
  records.append((dedup[key],n,rows))
 locations[o]=append(b''.join(struct.pack('<IHH',*v)for v in records));newsize[o]=0
for o,rows in tables.items():locations[o]=append(b''.join(struct.pack('<IHH',locations[bo],newsize[bo],rows) for bo,bn,rows in rows))
for i,fr in enumerate(frames):
 o=fr[0];fr[0]=locations[o]
 if sizes[i]:sizes[i]=newsize[o]
h=re.sub(r'(monsterFrames\[\]=\{).*?(\};)',lambda m:m[1]+','.join('{'+','.join(map(str,x))+'}'for x in frames)+m[2],h,count=1,flags=re.S)
h=re.sub(r'(campaignFrameBytes\[\]=\{)[^}]+',lambda m:m[1]+','.join(map(str,sizes)),h)
assert len(payload)-len(bank)<=priority['budget']
bankpath.write_bytes(payload);headpath.write_text(h)
r=dict(input_sha256=sha(bank),sha256=sha(payload),growth=len(payload)-len(bank),promoted=len(selected),selected=selected);report.write_text(json.dumps(r,indent=2)+'\n')
p=R/'campaign/monster-catalog.json';cat=json.loads(p.read_text());cat.update(bytes=len(payload),sha256=sha(payload));p.write_text(json.dumps(cat,indent=2)+'\n')
print('Promoted',len(selected),'slow sources; growth',r['growth'])
