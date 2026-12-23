"""Promote the measured Succubus caster hotspot without evicting other direct art.
Input is the direct-rows monster bank recorded below; adds exactly 3728 bytes.
"""
from pathlib import Path
import re,struct,ctypes,subprocess,json,hashlib
R=Path(__file__).resolve().parents[2];hp=R/'campaign/monster_assets.h';bp=R/'campaign/monster-pixels.bin';report=R/'campaign/caster-hot-frame.json'
h=hp.read_text();bank=bp.read_bytes();sha=hashlib.sha256(bank).hexdigest()
final=R/'campaign/native16-hot.json'
if final.exists() and json.loads(final.read_text()).get('monster_sha256')==sha:print('Native16 final tier already current');raise SystemExit

if report.exists() and json.loads(report.read_text())['output_sha256']==sha:print('Caster hotspot already packed');raise SystemExit
assert sha=='9c392ce9e19d46ae6f7c7648024ddca44bac1f5207b1c08d401b3fb70aa935ab'
frames=[list(map(int,re.findall(r'-?\d+',s)))for s in re.findall(r'\{([^{}]+)\}',h.split('monsterFrames[]={')[1].split('};')[0])]
sizes=list(map(int,re.search(r'campaignFrameBytes\[\]=\{([^}]+)',h)[1].split(',')))
indices=[15502,15503,15504]
subprocess.run(['cc','-shared','-fPIC','-O2',str(R/'campaign/fast_decode.c'),str(R/'campaign/direct_rows.c'),'-o',str(R/'build/caster-compare/hot-codec.so')],check=True)
lib=ctypes.CDLL(str(R/'build/caster-compare/hot-codec.so'))
for fun in [lib.campaignFastDecode,lib.campaignDecodeRows]:fun.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p,ctypes.c_uint]
changes={};checks=[]
for index in indices:
 off,w,ht=frames[index][:3];n=sizes[index];src=bank[off:off+(n&32767)];length=int.from_bytes(src[1:4],'little');dest=ctypes.create_string_buffer(length);assert lib.campaignFastDecode(dest,length,src,len(src))==0
 raw=dest.raw;bounds=raw[((w*ht+1)&~1):];packed=bytearray(bytes([32])+length.to_bytes(3,'little')+struct.pack('<HH',w,ht)+bounds+bytes(2*ht))
 if len(packed)<w:packed.extend(bytes(w-len(packed)))
 for y in range(ht):
  lo,hi=bounds[2*y:2*y+2];struct.pack_into('<H',packed,8+2*ht+2*y,len(packed));packed.extend(raw[y*w+lo:y*w+hi])
 assert len(packed)<32768
 check=ctypes.create_string_buffer(length);assert lib.campaignDecodeRows(check,length,bytes(packed),len(packed))==0;assert check.raw==raw
 oldlen=(len(src)+3)&~3;newlen=(len(packed)+3)&~3;changes[off]=(oldlen,bytes(packed),newlen-oldlen)
 checks.append(dict(frame=index,old_offset=off,extra_bytes=newlen-oldlen,decoded_sha256=hashlib.sha256(raw).hexdigest()))
def shifted(o):return o+sum(d for old,(_,_,d) in changes.items() if old<o)
payload=bytearray();last=0
for off,(oldlen,packed,delta) in sorted(changes.items()):
 payload.extend(bank[last:off]);payload.extend(packed);payload.extend(bytes((-len(packed))&3));last=off+oldlen
payload.extend(bank[last:]);delta=len(payload)-len(bank);assert delta==3728
seen=set()
for fr,sz in zip(frames,sizes):
 o,fw,fh=fr[:3]
 if not sz and o not in seen:
  seen.add(o)
  for y in range(0,fh,32):
   bo,bn,rows=struct.unpack_from('<IHH',bank,o+y//32*8);assert bo not in changes
   struct.pack_into('<IHH',payload,shifted(o)+y//32*8,shifted(bo),bn,rows)
for i,fr in enumerate(frames):
 if fr[0] in changes:sizes[i]=len(changes[fr[0]][1])|32768
 fr[0]=shifted(fr[0])
h=re.sub(r'(monsterFrames\[\]=\{).*?(\};)',lambda m:m[1]+','.join('{'+','.join(map(str,x))+'}'for x in frames)+m[2],h,count=1,flags=re.S)
h=re.sub(r'(campaignFrameBytes\[\]=\{).*?(\};)',lambda m:m[1]+','.join(map(str,sizes))+m[2],h,count=1,flags=re.S)
data=dict(frames=checks,extra_bytes=delta,input_sha256=sha,output_sha256=hashlib.sha256(payload).hexdigest(),before=len(bank),after=len(payload))
hp.write_text(h);bp.write_bytes(payload);report.write_text(json.dumps(data,indent=2)+'\n')
p=R/'campaign/monster-catalog.json';cat=json.loads(p.read_text());cat.update(bytes=len(payload),sha256=data['output_sha256']);p.write_text(json.dumps(cat,indent=2)+'\n');print(data)
