"""Decode every shipping compressed frame with the runtime C inflater.
Compare against independently produced source pixel hashes and Python zlib.
"""
from pathlib import Path
import ctypes,hashlib,json,re,subprocess,zlib
R=Path(__file__).resolve().parents[2]
subprocess.run(['cc','-shared','-fPIC','-O2',str(R/'campaign/vendor/tinf/tinflate.c'),str(R/'campaign/fast_decode.c'),str(R/'campaign/direct_rows.c'),'-o',str(R/'build/tinf-test.so')],check=True)
f=ctypes.CDLL(str(R/'build/tinf-test.so')).tinf_uncompress
f.argtypes=[ctypes.c_void_p,ctypes.POINTER(ctypes.c_uint),ctypes.c_void_p,ctypes.c_uint]
fast=ctypes.CDLL(str(R/'build/tinf-test.so')).campaignFastDecode
fast.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p,ctypes.c_uint]
direct=ctypes.CDLL(str(R/'build/tinf-test.so')).campaignDecodeRows
direct.argtypes=fast.argtypes
fast11=fast
fast11.argtypes=fast.argtypes
def unpack_lz(s):
 if s[0]==32:
  import struct
  size=int.from_bytes(s[1:4],'little');w,h=struct.unpack_from('<HH',s,4);out=bytearray([255])*(w*h)
  for y in range(h):
   lo,hi=s[8+y*2:10+y*2];off=struct.unpack_from('<H',s,8+2*h+2*y)[0];out[y*w+lo:y*w+hi]=s[off:off+hi-lo]
  out+=bytes(len(out)&1);out+=s[8:8+2*h];assert len(out)==size;return bytes(out)
 assert s[0] in (16,17)
 length=int.from_bytes(s[1:4],'little');out=bytearray();p=4
 while len(out)<length:
  flags=s[p];p+=1
  for bit in (128,64,32,16,8,4,2,1):
   if len(out)>=length:break
   if flags&bit:
    a,b=s[p:p+2];p+=2
    if s[0]==16:distance=((a&15)<<8|b)+1;count=(a>>4)+3
    elif a>>4>=2:distance=((a&15)<<8|b)+1;count=(a>>4)+1
    else:
     assert a>>4==0;count=((a&15)<<4|(b>>4))+17;distance=((b&15)<<8|s[p])+1;p+=1
    for _ in range(count):out.append(out[-distance])
   else:out.append(s[p]);p+=1
 assert len(out)==length
 return bytes(out)
def array(text,name):return list(map(int,re.search(r'\b'+name+r'\[\]\s*=\s*\{([^}]+)',text)[1].split(',')))
reports={r['bank']:r for r in json.loads((R/'campaign/shared-art-codec.json').read_text())}
reports['monster']=json.loads((R/'campaign/monster-catalog.json').read_text())
reports['wall']=json.loads((R/'campaign/region-art-manifest.json').read_text())
for name in ['monster','ranged','magic','wall']:
 data=(R/('campaign/region-walls.bin' if name=='wall' else f'campaign/{name}-pixels.bin')).read_bytes();h=(R/('campaign/region_art.h' if name=='wall' else 'campaign/'+name+'_'+('assets' if name=='monster' else 'codec')+'.h')).read_text()
 if name=='wall':offsets=array(h,'campaignWallOffsets');sizes=array(h,'campaignWallSizes')
 elif name=='monster':
  offsets=[int(x) for x in re.findall(r'\{(\d+),',h.split('monsterFrames[]={')[1].split('};')[0])];sizes=array(h,'campaignFrameBytes')
 else:offsets=array(h,'campaign'+name.capitalize()+'Offsets');sizes=array(h,'campaign'+name.capitalize()+'Sizes')
 digest=hashlib.sha256();largest=0
 monster_dims=[tuple(map(int,re.findall(r'-?\d+',x)))[1:3]for x in re.findall(r'\{([^{}]+)\}',h.split('monsterFrames[]={')[1].split('};')[0])] if name=='monster' else []
 if name=='magic':
  ms=(R/'magic_assets.h').read_text();magic_dims=[tuple(map(int,re.findall(r'-?\d+',x)))for x in re.findall(r'\{([^{}]+)\}',ms.split('magicFrames[]={')[1].split('};')[0])];magic_bounds=array(h,'campaignMagicBounds')
 for index,(off,n) in enumerate(zip(offsets,sizes)):
  import struct
  if name=='wall' and not n:
   decoded=data[off:off+2560];assert len(decoded)==2560;digest.update(decoded);largest=max(largest,len(decoded));continue
  if name=='magic' and not n:
   row,width,height,*_=magic_dims[index];bounds=magic_bounds;decoded=bytearray([255])*(width*height)
   for y in range(height):
    lo=bounds[row+y]&255;hi=bounds[row+y]>>8;at=struct.unpack_from('<H',data,off+2*y)[0]
    assert 0<=lo<=hi<=width and at>=2*height and off+at+hi-lo<=len(data)
    decoded[y*width+lo:y*width+hi]=data[off+at:off+at+hi-lo]
   digest.update(decoded);largest=max(largest,len(decoded));continue
  segments=[]
  if name=='monster' and not n:
   width,height=monster_dims[index]
   for band in range((height+31)//32):
    bo,bn,rows=struct.unpack_from('<IHH',data,off+8*band);assert rows==min(32,height-band*32);segments.append((bo,bn,width*rows))
  elif name=='monster' and n&32768:
   width,height=monster_dims[index];segments.append((off,n,width*height))
  else:segments.append((off,n,None))
  complete=bytearray()
  for so,sn,expected_size in segments:
   isfast=name!='wall' and sn&32768;nn=sn&32767 if isfast else sn
   source=data[so:so+nn];expected=unpack_lz(source) if isfast else zlib.decompress(source,-15)
   if expected_size is not None:
    rows=expected_size//width
    assert len(expected)==((expected_size+1)&~1)+2*rows
    for yy in range(rows):
     line=expected[yy*width:(yy+1)*width];live=[x for x,v in enumerate(line)if v!=255];lo=live[0]if live else width;hi=live[-1]+1 if live else width
     assert struct.unpack_from('<H',expected,((expected_size+1)&~1)+2*yy)[0]==lo|(hi<<8)
   dest=ctypes.create_string_buffer(38400);size=ctypes.c_uint(len(expected) if isfast else 38400)
   assert ((direct if source[0]==32 else fast11 if source[0]==17 else fast)(dest,size.value,source,nn) if isfast else f(dest,ctypes.byref(size),source,nn))==0
   decoded=dest.raw[:size.value];assert decoded==expected;complete.extend(decoded[:expected_size] if expected_size is not None else decoded)
  digest.update(complete);largest=max(largest,len(complete))
 assert digest.hexdigest()==reports[name]['source_pixel_hash']
 print(f'PASS {name}: {len(offsets)} frames, max {largest} bytes, exact source hash {digest.hexdigest()}')
