import hashlib,struct,subprocess
from pathlib import Path
from pcm import convert
import numpy as np
b=Path('../r4/Diablo-Quarter-v0.93-Greetings-R4.gba').read_bytes()
assert hashlib.sha256(b).hexdigest()=='61c8f43d2609f5c682d60521ae3797d04eef0fc487b0d8d2f0cba73af9abb52d'
rom=bytearray(b)
base=0x18ebf98
table=0x1ff1000
def get(data,i):
 p,n=struct.unpack_from('<II',data,table+i*8)
 return data[base+p:base+p+n]
clips={i:get(b,i) for i in range(1,48)}
regions=[(base+0x144200,base+1838364),(0x1ff1400,0x1ffec00)]
for p,e in regions:rom[p:e]=bytes(e-p)
p,e=regions[0]
data=Path('boss.bin').read_bytes()
assert p==0x1a30198
rom[p:p+len(data)]=data
p+=(len(data)+15)&~15
for i,v in sorted(clips.items(),key=lambda x:-len(x[1])):
 size=(len(v)+15)//16*16+1664
 if p+size>e and e==regions[0][1]:p,e=regions[1]
 assert p+size<=e,(p,e,size)
 struct.pack_into('<II',rom,table+i*8,p-base,len(v))
 rom[p:p+len(v)]=v
 p+=size
print('free',e-p)
for i in clips:assert get(rom,i)==clips[i]
subprocess.run('arm-none-eabi-gcc -O2 -mcpu=arm7tdmi -marm -ffreestanding -nostdlib -Wl,-Ttext=0x09a2b000,-e,tick boss.c -o boss.elf && arm-none-eabi-objcopy -O binary boss.elf bosscode.bin',shell=True,check=True)
sym={s[2]:int(s[0],16)-0x8000000 for l in subprocess.check_output(['arm-none-eabi-nm','boss.elf'],text=True).splitlines() if len(s:=l.split())==3}
code=Path('bosscode.bin').read_bytes()
start=0x1a2b000
assert len(code)<0x4000 and not any(b[start:start+len(code)])
rom[start:start+len(code)]=code
for a,key in [(0x20a44,'tick'),(0x41cdc,'notify'),(0x428cc,'altar'),(0x1a2a370,'fill'),(0x1a2a430,'fill')]:
 d=(sym[key]-a-8)//4
 assert -(1<<23)<=d<(1<<23)
 struct.pack_into('<I',rom,a,(0xea000000 if key=='notify' else 0xeb000000)|(d&0xffffff))
struct.pack_into("<I",rom,0x428d0,0xea00001d) # 0x4294c after altar writes the message
struct.pack_into('<I',rom,0x124,0x203ff20)
assert len(rom)==33554432 and rom[base:base+1301055]==b[base:base+1301055]
Path('Diablo-Quarter-v0.93-Boss-R5.gba').write_bytes(rom)
