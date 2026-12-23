from pathlib import Path
import struct,subprocess as sp,hashlib
def run(s):return sp.check_output(('arm-none-eabi-'+s).split()).decode()
b=bytearray(Path('QR51HQ.gba').read_bytes())
assert hashlib.sha256(b).hexdigest()=='44dfa4f17f3e29d7d566745efe1ec16481d9ee5c176084680913ee9b4a86487c'
run('gcc -mcpu=arm7tdmi -mthumb -Os -ffreestanding -fno-builtin -c r54/transport.c -o transport.o')
run('gcc -mcpu=arm7tdmi -marm -Os -ffreestanding -fno-builtin -fomit-frame-pointer -nostdlib -Wl,-T,r54/link.ld r54/info.c r54/quarter.c r54/ram.S transport.o -lgcc -o info.elf')
run('objcopy -O binary info.elf info.bin')
sym={x[2]:int(x[0],16)-0x8000000 for l in run('nm info.elf').splitlines() if len(x:=l.split())==3}
code=Path('info.bin').read_bytes()
print(len(code),b[0x45ef00:0x45ef10])
assert 0x457d70+len(code)<=0x45d000
b[0x457d70:0x457d70+len(code)]=code
def hook(a,name,old):
 assert struct.unpack_from('<I',b,a)[0]==old
 struct.pack_into('<I',b,a,0xeb000000|(((sym[name]-a-8)//4)&0xffffff))
hook(0x233b8,'panel',0xeb0009d6)
b[0x45ef08:0x45ef0a]=b'54'
hook(0x21648,'actor',0xeb013621)
# Keep the native notification timer and move world notices into the panel.
assert b[0x263cc:0x263d0]==bytes.fromhex('0000a0e3')
struct.pack_into('<I',b,0x263cc,0xea000043) # return via 264e0

# Redirect the original skill/effect row and its optional counter into the new layout.
for off in [0x25ee8,0x25f2c,0x26220,0x26264,0x26284]:
 hook(off,'effect',0xeb000000+((0x53060-off-8)//4))
hook(0x25f40,'counter',0xeb00f5b2)
hook(0x26244,"counter",0xeb00f4f1)
# R51 clears and writes the bottom border for its redundant statistics line.
assert struct.unpack_from('<I',b,0x25f48)[0]==0xe5950000
struct.pack_into('<I',b,0x25f48,0xea00005d)
def redirect(a,name,old,op=0xeb):
 assert struct.unpack_from('<I',b,a)[0]==(op<<24)|(((old-a-8)//4)&0xffffff)
 assert abs(sym[name]-a-8)<1<<25
 struct.pack_into('<I',b,a,(op<<24)|(((sym[name]-a-8)//4)&0xffffff))
for a in [0x2ae5c,0x2c388,0x3c0f0]:redirect(a,'check_id',0x45c1f0)
redirect(0x2ae70,'stable',0x45c3fc)
redirect(0x2c470,'restore',0x45c3fc)
redirect(0x2db9c,'snapshot',0x45c284)
redirect(0x2e68c,'record_hash',0x45c300,0xea)
redirect(0x3c0fc,'preflight',0x45c628)
redirect(0x3d390,'write_slot',0x45c66c,0xea)
redirect(0x1a2c408,'damage',0x1a2c874)
for a in [0x2b0b8,0x2c0bc]:redirect(a,'newhero',0x2d788)
# Move the complete frame, including both side beads and corner shadows.
# Copy from the unmodified HUD once at build time.
hud=0x85948
src=bytes(b)
for y in range(153,160):
 old=148+(y-153)
 x=hud+240*y+62
 z=hud+240*old+62
 b[x:x+118]=src[z:z+118]
assert b[hud+157*240+64:hud+157*240+178]==bytes([225])*114
Path('QR54Info.gba').write_bytes(b)
