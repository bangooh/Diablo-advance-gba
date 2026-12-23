import struct,subprocess as sp,hashlib
from pathlib import Path as P
b=bytearray(P('QR74.gba').read_bytes())
assert hashlib.sha256(b).hexdigest()=='3c3779e2d68715d82e64f96b61541d2635807064d8ebb3031b5a666b4987688a'
def put(a,v):struct.pack_into('<I',b,a,v)
def hook(a,name,op=0xea000000):put(a,op|((sym[name]-a-8)//4&0xffffff))
base=0x1a3c520
sp.run(['arm-none-eabi-as','-mcpu=arm7tdmi','fast.s','-o','fast.o'],check=True)
sp.run('arm-none-eabi-ld -T fast.ld fast.o -o fast.elf'.split(),check=True)
sym={l.split()[2]:int(l.split()[0],16)-0x8000000 for l in sp.check_output('arm-none-eabi-nm fast.elf'.split()).decode().splitlines() if len(l.split())==3}
sp.run('arm-none-eabi-objcopy -O binary fast.elf fast.bin'.split(),check=True)
code=P('fast.bin').read_bytes();print(len(code));assert len(code)<8270 and not any(b[base:base+len(code)])
b[base:base+len(code)]=code
hook(0x20d3c,'reset')
hook(0x20ec8,'blit')
struct.pack_into('<H',b,0x63324,0x4778)
assert sym['end_light']-sym['lighting']<=400
put(0x631f0,0x46c04778)
hook(0x631f4,'setup')
put(0x63328,0xe28df078)
exec(P("map.py").read_text())
b[0x45ef08:0x45ef0a]=b'75'
for a in (0x27ad0,0x27754):put(a,0xeb000000|((0x30434-a-8)//4&0xffffff))
put(0x27794,0xe3a01000)
P('QR75.gba').write_bytes(b)
