import struct,hashlib,pathlib
from pathlib import Path
d=bytearray(Path('R86.gba').read_bytes())
assert hashlib.sha256(d).hexdigest()=='fd3006fbe80c9cb019098aed8141a147505b2c4fef6656fa97bb14f0c8449517'
sym={l[2]:int(l[0],16)-0x8000000 for l in map(str.split,open('nm')) if len(l)==3}
for name,a,end in [('main',0x19cf28,0x19d970),('cross',0x1a2ce40,0x1a2cffc),('link',0x1a2c2c0,0x1a2c400),('gold',0x1a2df00,0x1a2dffc),('more',0x1a29f40,0x1a2a000)]:
 data=Path(name+'.bin').read_bytes()
 assert a+len(data)<=end and (name=='entry' or not any(d[a:a+len(data)])),name
 d[a:a+len(data)]=data
def word(a,v):struct.pack_into('<I',d,a,v)
for a,key in [(0x6780,'tableGate'),(0x4582e8,'townGate'),(0x29e4c,'tickGate'),(0x1a2d838,'effectGate')]:
 off=sym[key]-a-8
 assert -33554432<=off<33554432 and off%4==0
 word(a,(0xeb000000 if key=='tickGate' else 0x0a000000 if key=='tableGate' else 0xea000000)|((off//4)&0xffffff))
for a,key in [(0x1aab990,'tx'),(0x1aabb06,'rx')]:
 off=sym[key]-a-4
 struct.pack_into('<HH',d,a,0xf000|((off>>12)&2047),0xf800|((off>>1)&2047))
# Reuse the input engine's AC roll including unique base overrides.
# Return before percent modifiers, which are applied again when equipping.
src,dst=0x1c7a4,0x19d970
assert not any(d[dst:dst+0x178])
d[dst:dst+0x178]=d[src:src+0x178]
for offset in (0x1c83c,0x1c848,0x1c880,0x1c89c):
 op=struct.unpack_from('<I',d,offset)[0]
 assert op>>24==0xeb
 word(dst+offset-src,0xeb000000|((op-(dst-src)//4)&0xffffff))
for i,op in enumerate([0xe1a00005,0xe8bd41f0,0xe12fff1e]):word(dst+0x114+i*4,op)
Path('game.gba').write_bytes(d)
print(hashlib.sha256(d).hexdigest())
