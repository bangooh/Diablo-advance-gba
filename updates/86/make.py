import struct,hashlib,pathlib
from pathlib import Path
d=bytearray(Path('R85.gba').read_bytes())
assert hashlib.sha256(d).hexdigest()=='4f083f3dcab6708ac11e93b0730c09be9f4c76658f9dd9358e03c389a40f0e28'
sym={l[2]:int(l[0],16)-0x8000000 for l in map(str.split,open('nm')) if len(l)==3}
for name,a,end in [('rooms',0x1a299d8,0x1a2a000),('actors',0x1a2cc4c,0x1a2d000),('art',0x1a2c1a8,0x1a2c400),('more',0x1a2dec0,0x1a2dffc),('entry',0x1ff08ec,0x1ff0b00)]:
 data=Path(name+'.bin').read_bytes()
 assert a+len(data)<=end and (name=='entry' or not any(d[a:a+len(data)])),name
 d[a:a+len(data)]=data
def word(a,v):struct.pack_into('<I',d,a,v)
for a,key in [(0x30a28,'actorGate'),(0x538ac,'drawGate'),(0x288a4,'ignore')]:
 off=sym[key]-a-8
 assert -33554432<=off<33554432 and off%4==0
 word(a,(0xeb000000 if key=='actorGate' else 0xea000000)|((off//4)&0xffffff))
for a in [0x1a2ac60,0x1a2ade2]:
 off=sym['selectRoom']-a-4
 struct.pack_into('<HH',d,a,0xf000|((off>>12)&2047),0xf800|((off>>1)&2047))
word(0x2d7ac,0xe3a0100f)
word(0x1a2d93c,0xe210000f)
Path('game.gba').write_bytes(d)
print(hashlib.sha256(d).hexdigest())
