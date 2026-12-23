import struct,hashlib,subprocess
from pathlib import Path
b=Path('Diablo-Quarter-v0.8.1.gba').read_bytes()
assert hashlib.sha256(b).hexdigest()=='9137bc447b7dd7ccf20f05c7479b1a9344de57469abbbd8feee0ee40cb0e5db1'
rom=bytearray(b)
for x in [0x308,0x30c,0x310,0x444,0x448,0x454,0x460]:
 pos=0x1a2a000+x
 offset=struct.unpack_from('<I',rom,pos)[0]-0x30072c0
 assert offset in (0,16,128,256)
 struct.pack_into('<I',rom,pos,0x6017000+offset)
rom[0x1a2b000:0x1a2b000+2440]=bytes(2440)
subprocess.run('arm-none-eabi-gcc -O2 -mcpu=arm7tdmi -marm -ffreestanding -nostdlib -Wl,-Ttext=0x09a2b000,-e,tick -fno-strict-aliasing mixer.c ring.c access.c -o boss.elf && arm-none-eabi-objcopy -O binary boss.elf bosscode.bin',shell=True,check=True)
sym={s[2]:int(s[0],16)-0x8000000 for l in subprocess.check_output(['arm-none-eabi-nm','boss.elf'],text=True).splitlines() if len(s:=l.split())==3}
code=Path('bosscode.bin').read_bytes()
start=0x1a2b000
assert len(code)<0x2000 and not any(rom[start:start+len(code)])
rom[start:start+len(code)]=code
for a,key in [(0x28364,'entrance'),(0x264dc,'panel'),(0x2a038,'limit'),(0x1a2a26c,'fill'),(0x1a2a274,'fill'),(0x284c8,'contact'),(0x20a44,'tick'),(0x41cdc,'notify'),(0x428cc,'altar'),(0x1a2a370,'fill'),(0x1a2a430,'fill')]:
 d=(sym[key]-a-8)//4
 assert -(1<<23)<=d<(1<<23)
 struct.pack_into('<I',rom,a,(0xea000000 if key in ('notify','limit','panel') else 0xeb000000)|(d&0xffffff))
struct.pack_into("<I",rom,0x428d0,0xea00001d) # 0x4294c after altar writes the message
struct.pack_into('<I',rom,0x124,0x203ff28)
assert len(rom)==33554432 and rom[0x18ebf98:0x1a2a000]==b[0x18ebf98:0x1a2a000]
exec(Path("shopfix.py").read_text())
Path('Diablo-Quarter-v0.8.1-P0.gba').write_bytes(rom)
