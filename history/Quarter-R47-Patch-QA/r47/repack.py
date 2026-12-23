from pathlib import Path
import ctypes as ct,sys,glob,struct,collections,zlib
root=Path('r46/codec')
sys.path.insert(0,str(root.resolve()))
from pose_codec import encode
import subprocess
subprocess.check_call(['cc','-O3','-shared','-fPIC',str(root/'fast_decode.c'),'-o',str(root/'check.so')])
dec=ct.CDLL(str(root/'check.so')).campaignFastDecode
dec.argtypes=[ct.c_void_p,ct.c_uint,ct.c_void_p,ct.c_uint]
b=bytearray(Path(glob.glob('r46/*.gba')[0]).read_bytes())
from share import share
free=[share(b)]
for base,oa,sa,count,end in [(0x1597d7c,0x1154a0,0x114450,2088,2752972-261900),(0x148a730,0x1304a8,0x131190,826,741032)]:
 off=struct.unpack_from('<%dI'%count,b,oa);sz=struct.unpack_from('<%dH'%count,b,sa)
 d=dict(zip(off,sz));out=bytearray();mapping={};savings=[]
 for i,j in zip(sorted(d),sorted(d)[1:]+[end]):
  raw=bytes(b[base+i:base+j]);n=d[i];dst=raw
  if n and raw[0] in (16,17):
   size=int.from_bytes(raw[1:4],'little');assert size<=38400
   buf=ct.create_string_buffer(size)
   assert not dec(buf,size,raw,n&32767)
   tmp=encode(buf.raw)
   if tmp and len(tmp)+43<len(raw):
    check=ct.create_string_buffer(size)
    assert not dec(check,size,tmp,len(tmp)) and check.raw==buf.raw
    dst=tmp+bytes(-len(tmp)%4);n=len(dst)|32768
    savings.append(len(raw)-len(dst))
  mapping[i]=(len(out),n);out.extend(dst)
 print(hex(base),len(savings),end-len(out),sum(k for k in savings if k>=200))
 for k,i in enumerate(off):
  x,y=mapping[i]
  struct.pack_into('<I',b,oa+k*4,x)
  struct.pack_into('<H',b,sa+k*2,y)
  if not sz[k]:assert not y
 b[base:base+len(out)]=out
 free.append((base+len(out),base+end))
