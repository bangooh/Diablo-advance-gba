from pathlib import Path
import struct,subprocess as sp,hashlib
def run(s):return sp.check_output(('arm-none-eabi-'+s).split()).decode()
b=bytearray(Path('QR51HQ.gba').read_bytes())
assert hashlib.sha256(b).hexdigest()=='44dfa4f17f3e29d7d566745efe1ec16481d9ee5c176084680913ee9b4a86487c'
run('gcc -mcpu=arm7tdmi -marm -Os -ffreestanding -fno-builtin -fomit-frame-pointer -nostdlib -Wl,-T,r52/link.ld r52/info.c -lgcc -o info.elf')
run('objcopy -O binary info.elf info.bin')
sym={x[2]:int(x[0],16)-0x8000000 for l in run('nm info.elf').splitlines() if len(x:=l.split())==3}
code=Path('info.bin').read_bytes()
print(len(code),b[0x45ef00:0x45ef10])
assert 0x457d70+len(code)<=0x45c000
b[0x457d70:0x457d70+len(code)]=code
def hook(a,name,old):
 assert struct.unpack_from('<I',b,a)[0]==old
 struct.pack_into('<I',b,a,0xeb000000|(((sym[name]-a-8)//4)&0xffffff))
hook(0x233b8,'panel',0xeb0009d6)
b[0x45ef08:0x45ef0a]=b'52'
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
Path('QR52Info.gba').write_bytes(b)
