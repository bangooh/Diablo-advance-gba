from pathlib import Path
import struct,hashlib,re
d=bytearray(Path('R87.gba').read_bytes())
assert hashlib.sha256(d).hexdigest()=='c9e4227dc3eb38f1f5ddc9c04a5b7f45d1d547b78f2833ca8358110f994bdd81'
sym={l[2]:int(l[0],16)-0x8000000 for l in map(str.split,open('nm')) if len(l)==3}
def word(a,v):struct.pack_into('<I',d,a,v)
def branch(a,name,link=False):
 off=sym[name]-a-8
 assert -33554432<=off<33554432 and off%4==0
 word(a,(0xeb000000 if link else 0xea000000)|((off//4)&0xffffff))
# 17192 escape bytes for the complete 16-byte monster frame directory.
assert (0xfbc64-0xb89e4)//16==17192
assert d[0x238d2e:0x23d056]==b'\xff'*17192
assert [m.start() for m in re.finditer(re.escape(struct.pack('<I',0x8238d2e)),d)]==[0x2c2c,0x61ae0]
for a,old,new in [(0x2b1c,0xe7d0000b,0xe3a000ff),(0x61a8c,0xe7d22240,0xe3a020ff)]:
 assert struct.unpack_from('<I',d,a)[0]==old
 word(a,new)
link=Path("link.bin").read_bytes()
assert len(link)<=320 and not any(d[0x1a2c30c:0x1a2c2c0+len(link)])
d[0x1a2c2c0:0x1a2c2c0+len(link)]=link
for a,key in [(0x1aab990,"tx"),(0x1aabb06,"rx")]:
 off=sym[key]-a-4
 struct.pack_into("<HH",d,a,0xf000|((off>>12)&2047),0xf800|((off>>1)&2047))
code=Path('work.bin').read_bytes()
print('work',len(code),'bytes, free',17190-len(code))
assert len(code)<=17190
d[0x238d30:0x238d30+len(code)]=code
branch(0x4581f4,"hudGate")
branch(0x458234,'nameGate')
branch(0x1a2d838,'effectGate')
branch(0x29e4c,'tickGate',True)
branch(0x4a6c8,'seedGate')
word(0x1ff0934,0x8000001+sym['populate'])
branch(0x27508,"trapGate",True)
branch(0x538ac,'artGate')
branch(0x28d50,'openGate',True)
assert struct.unpack_from("<I",d,0x3f4b4)[0]==0xe1a01001
Path("practice.gba").write_bytes(d)
word(0x3f4b4,0xe0411000)
Path('game.gba').write_bytes(d)
print(hashlib.sha256(d).hexdigest())
