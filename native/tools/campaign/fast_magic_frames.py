"""Repack magic or ranged frames losslessly with the runtime LZ10/LZ11 fast decoder."""
from pathlib import Path
import re,json,hashlib,zlib,ctypes,subprocess,argparse
p=argparse.ArgumentParser();p.add_argument("--bank",choices=["magic","ranged"],default="magic");name=p.parse_args().bank;symbol="campaign"+name.capitalize()
r=Path(__file__).resolve().parents[2];hp=r/f'campaign/{name}_codec.h';bp=r/f'campaign/{name}-pixels.bin';mp=r/'campaign/shared-art-codec.json'
h=hp.read_text();bank=bp.read_bytes();sizes=list(map(int,re.search(symbol+r'Sizes\[\]=\{([^}]+)',h)[1].split(',')));offsets=list(map(int,re.search(symbol+r'Offsets\[\]=\{([^}]+)',h)[1].split(',')))
if all(n&32768 for n in sizes):print('Fast',name,'bank already current');raise SystemExit
assert not any(n&32768 for n in sizes)
subprocess.run(['cc','-shared','-fPIC','-O3',str(r/'tools/campaign/lz77.c'),str(r/'tools/campaign/lz11.c'),'-o',str(r/'build/magic-lz.so')],check=True)
lib=ctypes.CDLL(str(r/'build/magic-lz.so'));funcs=[lib.campaign_lz77,lib.campaign_lz11]
for f in funcs:f.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p]
buf=ctypes.create_string_buffer(50000);seen={};out=bytearray();oo=[];ss=[];digest=hashlib.sha256()
for off,n in zip(offsets,sizes):
 raw=zlib.decompress(bank[off:off+n],-15);digest.update(raw)
 if off not in seen:
  choices=[]
  for f in funcs:count=f(raw,len(raw),buf);choices.append(buf.raw[:count])
  packed=min(choices,key=len);assert len(packed)<32768
  while len(out)&3:out.append(0)
  seen[off]=(len(out),len(packed)|32768);out.extend(packed)
 a,b=seen[off];oo.append(a);ss.append(b)
m=json.loads(mp.read_text());report=next(x for x in m if x['bank']==name);assert digest.hexdigest()==report['source_pixel_hash']
h=re.sub(r'('+symbol+r'Offsets\[\]=\{)[^}]+',lambda x:x[1]+','.join(map(str,oo)),h);h=re.sub(r'('+symbol+r'Sizes\[\]=\{)[^}]+',lambda x:x[1]+','.join(map(str,ss)),h)
report.update(codec='lz10-lz11',compressed_bytes=len(out),sha256=hashlib.sha256(out).hexdigest());hp.write_text(h);bp.write_bytes(out);mp.write_text(json.dumps(m,indent=2)+'\n');print(name,'bank',len(bank),'->',len(out),'growth',len(out)-len(bank))
