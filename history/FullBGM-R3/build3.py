from pathlib import Path
import struct,hashlib,subprocess
rom=bytearray(Path('../Diablo-Quarter-v0.93-Voice-R2.gba').read_bytes())
assert hashlib.sha256(rom).hexdigest()=='d84abc0b0c31a3045f9a3e2c919f137a195b20dadb3964580860d6d02664e1ae'
base=0x18ebf98
music=Path('music.bin').read_bytes()
pos=0x1a2a000
assert base+len(music)<pos
subprocess.run('arm-none-eabi-gcc -O2 -marm -mcpu=arm7tdmi -fno-strict-aliasing -ffreestanding -nostdlib -Wl,-Ttext=0x09a2a000,-e,start player.c -o player.elf && arm-none-eabi-objcopy -O binary player.elf player.bin',shell=True,check=True)
symbols={s[2]:int(s[0],16)-0x8000000 for l in subprocess.check_output(['arm-none-eabi-nm','player.elf'],text=True).splitlines() if len(s:=l.split())==3}
code=Path('player.bin').read_bytes()
assert pos+len(code)<base+0x144000
rom[base:base+0x144000]=bytes(0x144000)
rom[base:base+len(music)]=music
rom[pos:pos+len(code)]=code
for src,name in [(0x20768,'start'),(0x26bb0,'feed')]:
 struct.pack_into('<I',rom,src,0xea000000|((symbols[name]-src-8)//4))
struct.pack_into('<I',rom,0x124,0x203ff00)
assert len(rom)==1<<25
Path('Diablo-Quarter-v0.93-FullBGM-R3.gba').write_bytes(rom)
