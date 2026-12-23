"""Validate all shipping 75% frames against a pre-scale source bank.
Usage: python test_large_monster_scale.py BASELINE_DIR
"""
from pathlib import Path
import re,struct,ctypes,json,subprocess,hashlib,sys
R=Path.cwd();out=R/'build/large75-release';base=Path(sys.argv[1]);h=(base/'monster_assets.h').read_text()
orig=[tuple(map(int,re.findall(r'-?\d+',s)))for s in re.findall(r'\{([^{}]+)\}',h.split('monsterFrames[]={')[1].split('};')[0])];sizes=list(map(int,re.search(r'campaignFrameBytes\[\]=\{([^}]+)',h)[1].split(',')));bank=(base/'monster-pixels.bin').read_bytes()
out.mkdir(parents=True,exist_ok=True)
subprocess.run(['cc','-shared','-fPIC','-O2','campaign/vendor/tinf/tinflate.c','campaign/fast_decode.c','-o',str(out/'codec.so')],check=True);lib=ctypes.CDLL(str(out/'codec.so'));f=lib.tinf_uncompress;f.argtypes=[ctypes.c_void_p,ctypes.POINTER(ctypes.c_uint),ctypes.c_void_p,ctypes.c_uint];fast=lib.campaignFastDecode;fast.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p,ctypes.c_uint]
def decode(b,off,n,size):
 source=b[off:off+(n&32767)];dest=ctypes.create_string_buffer(size+16);nsize=ctypes.c_uint(size);assert (fast(dest,size,source,n&32767)if n&32768 else f(dest,ctypes.byref(nsize),source,n))==0;assert nsize.value==size;return dest.raw[:size]
original={};results=[]
for p in [75]:
 info=json.loads((R/'campaign/large-monster-scale.json').read_text());selected=set()
 for k,t in enumerate(h.split('monsterTypes[]={')[1].split('};')[0].splitlines()):
  if k in info['kinds']:
   for a,n,r in re.findall(r'\{(\d+),(\d+),(\d+)\}',t):selected.update(range(int(a),int(a)+8*int(n)))
 syms={l.split()[2]:int(l.split()[0],16)-0x08000000 for l in (R/'build/large75-symbols.txt').read_text().splitlines()if len(l.split())==3};rom=(R/'Diablo-Quarter-v0.93-large75.gba').read_bytes();newbank=rom[syms['monsterPixels']:];done=set()
 for i,old in enumerate(orig):
  frame=struct.unpack_from('<IHHhhhh',rom,syms['monsterFrames']+i*16);n=struct.unpack_from('<H',rom,syms['campaignFrameBytes']+i*2)[0];off,w,ht,*anchors=old;shrunk=i in selected
  assert frame[1:3]==((max(1,(w*p+50)//100),max(1,(ht*p+50)//100))if shrunk else (w,ht))
  assert frame[3:]==(tuple((v*p+50)//100 for v in anchors)if shrunk else tuple(anchors));key=(off,frame[0],frame[1],frame[2])
  if key in done:continue
  done.add(key)
  if off not in original:original[off]=decode(bank,off,sizes[i],w*ht)
  raw=original[off];actual=bytearray()
  if n:actual=decode(newbank,frame[0],n,frame[1]*frame[2])
  else:
   nw,nh=frame[1:3]
   for band in range((nh+31)//32):
    off2,n2,rows=struct.unpack_from('<IHH',newbank,frame[0]+8*band);count=nw*rows
    actual.extend(decode(newbank,off2,n2,((count+1)&~1)+2*rows)[:count])
  if shrunk:
   nw,nh=frame[1:3];expected=bytes(raw[min(ht-1,(2*y+1)*ht//(2*nh))*w+min(w-1,(2*x+1)*w//(2*nw))]for y in range(nh)for x in range(nw));assert actual==expected
  else:assert actual==raw
 results.append({'percent':p,'slots':len(orig),'unique_pairs':len(done),'pixel_validation':'matches center-nearest resize; unselected frames identical','sha256':hashlib.sha256(rom).hexdigest()});print(results[-1],flush=True)
(out/'pixel-validation.json').write_text(json.dumps(results,indent=2)+'\n')
