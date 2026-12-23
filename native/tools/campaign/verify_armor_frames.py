"""Check every costume pose in a linked ROM against the input MPQ and light warrior bank."""
import sys,struct,re,ctypes
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[2]))
from build_armor import extract,crop
from tools.campaign.pose_codec import compile_codec
label=sys.argv[1]
rom=Path(f'Diablo-Quarter-v0.93-{label}.gba').read_bytes()
sym={k:int(a,16)-0x8000000 for a,k in re.findall(r'^(\w+) \w (\w+)$',Path(f'build/{label}-symbols.txt').read_text(),re.M)}
frames=extract(sys.argv[2]);decode=compile_codec()
count=casts=0
for ci,code in enumerate(['WLS','WMS','WHS','RMB','RHB','SMT','SHT']):
 for ai,act in enumerate(['AS','AW','AT','FM','LM','QM']):
  if code+act not in frames:continue
  start=struct.unpack_from('<H',rom,sym['armorFirst']+2*(6*ci+ai))[0]
  for j,pose in enumerate(frames[code+act]):
   o,b,w,h,x,y=struct.unpack_from('<IHBBhh',rom,sym['armorFrames']+12*(start+j))
   p=sym['armorPixels']+o
   if b:
    buf=ctypes.create_string_buffer(w*h)
    assert not decode(buf,w*h,rom[p:p+(b&32767)],b&32767)
    pixels=buf.raw
   else:
    pixels=bytearray([255])*(w*h)
    for k in range(h):
     lo,hi=rom[p+2*k:p+2*k+2];off=struct.unpack_from('<H',rom,p+2*(h+k))[0]
     pixels[k*w+lo:k*w+hi]=rom[p+off:p+off+hi-lo]
   assert (w,h,x,y,pixels)==crop(pose),(code,act,j)
   count+=1;casts+=ai>=3
print('PASS',count,'poses including',casts,'casts. ROM spare bytes:',len(rom)-len(rom.rstrip(b'\xff')))
