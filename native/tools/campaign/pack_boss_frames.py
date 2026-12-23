"""Lossless boss tier, after pack_latency_frames. Host-only optimal LZ11 parse.
Keeps runtime format, dimensions, palettes and animation counts unchanged.
"""
from pathlib import Path
import re,struct,ctypes,subprocess,json,hashlib,zlib,pickle
R=Path(__file__).resolve().parents[2];B=R/'campaign';report=B/'boss-frames.json'
sha=lambda x:hashlib.sha256(x).hexdigest()
bank=(B/'monster-pixels.bin').read_bytes();h=(B/'monster_assets.h').read_text()
if report.exists() and json.loads(report.read_text())['sha256']==sha(bank):
 print('Boss tier current');raise SystemExit
assert sha(bank)==json.loads((B/'latency-frames.json').read_text())['sha256'],'Run after latency tier'
fs=[list(map(int,re.findall(r'-?\d+',s)))for s in re.findall(r'\{([^{}]+)\}',h.split('monsterFrames[]={')[1].split('};')[0])]
sizes=list(map(int,re.search(r'campaignFrameBytes\[\]=\{([^}]+)',h)[1].split(',')))
subprocess.run(['cc','-shared','-fPIC','-O3',str(R/'tools/campaign/lz11_opt.c'),str(R/'campaign/fast_decode.c'),'-o',str(R/'build/boss-codec.so')],check=True)
lib=ctypes.CDLL(str(R/'build/boss-codec.so'));enc=lib.campaign_lz11_opt;enc.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p];dec=lib.campaignFastDecode;dec.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p,ctypes.c_uint];out=ctypes.create_string_buffer(65536)
def raw(src,n):
 if not n&32768:return zlib.decompress(src,-15)
 size=int.from_bytes(src[1:4],'little');buf=ctypes.create_string_buffer(size);assert dec(buf,size,src,len(src))==0;return buf.raw
cachefile=R/'build/boss-encode-cache.pkl'
cache=pickle.loads(cachefile.read_bytes()) if cachefile.exists() else {}
def encode(data):
 key=sha(data)
 if key in cache:return cache[key]
 n=enc(data,len(data),out);assert 0<n<32768;p=out.raw[:n];assert raw(p,n|32768)==data;cache[key]=p;return p
units={};tables={};dims={}
for (o,w,ht,*_),n in zip(fs,sizes):
 if n:units[o]=n;dims[o]=(w,ht)
 else:
  tables[o]=[struct.unpack_from('<IHH',bank,o+y//32*8)for y in range(0,ht,32)]
  for bo,bn,rows in tables[o]:units[bo]=bn
protected=set()
for kind,line in enumerate(h.split('monsterTypes[]={')[1].split('};')[0].splitlines()):
 if kind not in (84,87,95,96):continue
 for a,n,_ in re.findall(r'\{(\d+),(\d+),(\d+)\}',line):
  for i in range(int(a),int(a)+8*int(n)):
   o=fs[i][0];protected.update([v[0]for v in tables[o]]if o in tables else[o])
new={};saved=0;compacted=0
for o,n in units.items():
 p=bank[o:o+(n&32767)];nn=n
 if o not in protected and n&32768 and p[0]in(16,17):
  q=encode(raw(p,n))
  if len(q)<len(p):saved+=len(p)-len(q);p=q;nn=len(p)|32768;compacted+=1
 new[o]=(p,nn)
print('Compacted',compacted,'sources; saved',saved,flush=True)
prior={54:10,55:10,96:8,104:7,100:7,98:5,101:4,102:4,97:3,99:2};weights={};owners={}
for kind,line in enumerate(h.split('monsterTypes[]={')[1].split('};')[0].splitlines()):
 if kind not in prior:continue
 for action,(a,n,_) in enumerate(re.findall(r'\{(\d+),(\d+),(\d+)\}',line)):
  if action==4:continue
  for i in range(int(a),int(a)+8*int(n)):
   o=fs[i][0]
   for bo in ([v[0]for v in tables[o]]if o in tables else[o]):
    weights[bo]=max(weights.get(bo,0),prior[kind]*(3 if action in(2,3)else 1));owners.setdefault(bo,set()).add(kind)
candidates=[]
for o,weight in weights.items():
 p,n=new[o]
 if n&32768:continue
 data=raw(p,n)
 if o in dims:
  w,ht=dims[o];assert len(data)==w*ht;d=bytearray(data);d.extend(bytes(len(d)&1))
  for y in range(ht):
   live=[x for x in range(w)if data[y*w+x]!=255];d.extend(bytes([live[0]if live else w,live[-1]+1 if live else w]))
  data=bytes(d)
 q=encode(data);cost=len(q)-((len(p)+3)&~3)
 candidates.append((weight*len(data)/max(1,cost),o,cost,q))
spent=0;selected=[]
for score,o,cost,q in sorted(candidates,reverse=True):
 if spent+cost>saved+2048:continue
 new[o]=(q,len(q)|32768);spent+=cost;selected.append({'offset':o,'cost':cost,'kinds':sorted(owners[o])})
payload=bytearray();locations={};dedup={}
def append(p):
 while len(payload)&3:payload.append(0)
 at=len(payload);payload.extend(p);return at
for o,(p,n)in new.items():
 key=(n,p)
 if key not in dedup:dedup[key]=append(p)
 locations[o]=dedup[key]
for o,rows in tables.items():locations[o]=append(b''.join(struct.pack('<IHH',locations[bo],new[bo][1],r)for bo,bn,r in rows))
for i,fr in enumerate(fs):
 o=fr[0];fr[0]=locations[o]
 if sizes[i]:sizes[i]=new[o][1]
h=re.sub(r'(monsterFrames\[\]=\{).*?(\};)',lambda m:m[1]+','.join('{'+','.join(map(str,x))+'}'for x in fs)+m[2],h,count=1,flags=re.S)
h=re.sub(r'(campaignFrameBytes\[\]=\{)[^}]+',lambda m:m[1]+','.join(map(str,sizes)),h)
assert len(payload)<=len(bank)+2048
(B/'monster-pixels.bin').write_bytes(payload);(B/'monster_assets.h').write_text(h)
report.write_text(json.dumps(dict(input_sha256=sha(bank),sha256=sha(payload),saved=saved,compacted=compacted,growth=len(payload)-len(bank),promoted=len(selected),selected=selected),indent=2)+'\n')
p=B/'monster-catalog.json';c=json.loads(p.read_text());c.update(bytes=len(payload),sha256=sha(payload));p.write_text(json.dumps(c,indent=2)+'\n');cachefile.write_bytes(pickle.dumps(cache));print('Promoted',len(selected),'growth',len(payload)-len(bank),flush=True)
