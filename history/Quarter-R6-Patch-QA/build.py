from pathlib import Path
import hashlib,struct,subprocess
b=Path('../r5/Diablo-Quarter-v0.93-Boss-R5.gba').read_bytes()
assert hashlib.sha256(b).hexdigest()=='d73ce2eee8afba0e35c03788467560a8fea4e4bf015d416184047f148e55f227'
rom=bytearray(b)
base=0x18ebf98
p=0x1a30198
rom[p+26425:p+58170]=b[p+51485:p+58170]+bytes(25060)
for i,j in [(26425,31780),(31780,39550),(39550,51485)]:assert b[p+i:p+j] not in rom
rom[0x1a2b000:0x1a2b000+1896]=bytes(1896)
subprocess.run('arm-none-eabi-gcc -O2 -mcpu=arm7tdmi -marm -ffreestanding -nostdlib -Wl,-Ttext=0x09a2b000,-e,tick boss.c -o boss.elf && arm-none-eabi-objcopy -O binary boss.elf bosscode.bin',shell=True,check=True)
sym={s[2]:int(s[0],16)-0x8000000 for l in subprocess.check_output(['arm-none-eabi-nm','boss.elf'],text=True).splitlines() if len(s:=l.split())==3}
code=Path('bosscode.bin').read_bytes()
start=0x1a2b000
assert len(code)<0x4000 and not any(rom[start:start+len(code)])
rom[start:start+len(code)]=code
for a,key in [(0x20a44,'tick'),(0x41cdc,'notify'),(0x428cc,'altar'),(0x1a2a370,'fill'),(0x1a2a430,'fill')]:
 d=(sym[key]-a-8)//4
 assert -(1<<23)<=d<(1<<23)
 struct.pack_into('<I',rom,a,(0xea000000 if key=='notify' else 0xeb000000)|(d&0xffffff))
struct.pack_into("<I",rom,0x428d0,0xea00001d) # 0x4294c after altar writes the message
struct.pack_into('<I',rom,0x124,0x203ff20)
assert len(rom)==33554432 and rom[base:base+1301055]==b[base:base+1301055]
Path('Diablo-Quarter-v0.93-Boss-R6.gba').write_bytes(rom)
