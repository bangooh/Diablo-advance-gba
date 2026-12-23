import hashlib,struct,subprocess
from pathlib import Path
from pcm import convert
import numpy as np
b=Path('../r3/Diablo-Quarter-v0.93-FullBGM-R3.gba').read_bytes()
assert hashlib.sha256(b).hexdigest()=='57e2920956cd144c1d6677372a2b9f06a9cda3002a27a6112ed383f7379a672b'
rom=bytearray(b)
base=0x18ebf98
table=0x1ff1000
def get(data,i):
 p,n=struct.unpack_from('<II',data,table+i*8)
 return data[base+p:base+p+n]
clips={i:get(b,i) for i in range(1,40)}
for npc in [0,1,3,4,5,6,7,8]:
 x=convert('npc%d.wav'%npc)
 x-=x.mean()
 x[:32]*=np.linspace(0,1,32)
 x[-96:]*=np.linspace(1,0,96)
 y=np.rint(106*np.tanh(x*28/(106*x.std()))).astype('i1').tobytes()
 assert len(y)*8/3<65535
 clips[len(clips)+1]=y
# Repack the PCM, retaining a silent DMA tail after each clip.
regions=[(base+0x144200,base+1838364),(0x1ff1400,0x1ffec00)]
for p,e in regions:rom[p:e]=bytes(e-p)
p,e=regions[0]
for i,v in sorted(clips.items(),key=lambda x:-len(x[1])):
 size=(len(v)+15)//16*16+3072
 if p+size>e and e==regions[0][1]:p,e=regions[1]
 assert p+size<=e,(p,e,size)
 struct.pack_into('<II',rom,table+i*8,p-base,len(v))
 rom[p:p+len(v)]=v
 p+=size
print('free',e-p)
for i in clips:assert get(rom,i)==clips[i]
hook=0x1ff0b00
subprocess.run('arm-none-eabi-gcc -Os -mcpu=arm7tdmi -marm -ffreestanding -nostdlib -Wl,-Ttext=0x09ff0b00,-e,greet greet.c -o greet.elf && arm-none-eabi-objcopy -O binary greet.elf greet.bin',shell=True,check=True)
code=Path('greet.bin').read_bytes()
assert len(code)<0x500 and set(b[hook:hook+len(code)])<={255,0}
rom[hook:hook+len(code)]=code
struct.pack_into('<I',rom,0x284c8,0xeb000000|((hook-0x284d0)//4))
symbols={s[2]:int(s[0],16)-0x8000000 for l in subprocess.check_output(["arm-none-eabi-nm","greet.elf"],text=True).splitlines() if len(s:=l.split())==3}
assert symbols["greet"]==hook
struct.pack_into("<I",rom,0x26bb0,0xea000000|((symbols["service"]-0x26bb8)//4))
assert len(rom)==33554432 and rom[base:base+0x144000]==b[base:base+0x144000]
Path('Diablo-Quarter-v0.93-Greetings-R4.gba').write_bytes(rom)
