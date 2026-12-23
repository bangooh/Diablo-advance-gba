from pathlib import Path
import hashlib,struct,subprocess
import numpy as np, sys
b=Path(sys.argv[1]).read_bytes()
assert hashlib.sha256(b).hexdigest()=="2477e4a41e6693596cf9a07c18c9e09cced8d82b04789385235c6f90e0740695"
rom=bytearray(b)
base=0x18ebf98
assert b[0x787ee:0x787f5]==b"V 0.93\0"
rom[0x787ee:0x787f5]=b"V0.8.1\0"
for i in range(1,17):
 off,n=struct.unpack_from("<II",b,0x1ff1000+8*i)
 off+=base
 x=np.frombuffer(b,"i1",n,off).astype(float)
 gain=np.clip(15/max(x.std(),1),0.85,3)
 y=x*gain
 y=np.sign(y)*np.where(abs(y)>90,90+26*np.tanh((abs(y)-90)/26),abs(y))
 y[:8]*=np.linspace(0,1,8)
 y[-32:]*=np.linspace(1,0,32)
 rom[off:off+n]=np.rint(y).astype("i1").tobytes()
 print(i,n,round(x.std(),2),round(y.std(),2))
rom[0x1a2b000:0x1a2b000+2028]=bytes(2028)
subprocess.run('arm-none-eabi-gcc -O2 -mcpu=arm7tdmi -marm -ffreestanding -nostdlib -Wl,-Ttext=0x09a2b000,-e,tick boss.c -o boss.elf && arm-none-eabi-objcopy -O binary boss.elf bosscode.bin',shell=True,check=True)
sym={s[2]:int(s[0],16)-0x8000000 for l in subprocess.check_output(['arm-none-eabi-nm','boss.elf'],text=True).splitlines() if len(s:=l.split())==3}
code=Path('bosscode.bin').read_bytes()
start=0x1a2b000
assert len(code)<0x4000 and not any(rom[start:start+len(code)])
rom[start:start+len(code)]=code
for a,key in [(0x2a038,'limit'),(0x1a2a26c,'fill'),(0x1a2a274,'fill'),(0x284c8,'contact'),(0x20a44,'tick'),(0x41cdc,'notify'),(0x428cc,'altar'),(0x1a2a370,'fill'),(0x1a2a430,'fill')]:
 d=(sym[key]-a-8)//4
 assert -(1<<23)<=d<(1<<23)
 struct.pack_into('<I',rom,a,(0xea000000 if key in ('notify','limit') else 0xeb000000)|(d&0xffffff))
struct.pack_into("<I",rom,0x428d0,0xea00001d) # 0x4294c after altar writes the message
struct.pack_into('<I',rom,0x124,0x203ff20)
assert len(rom)==33554432 and rom[base:base+1301055]==b[base:base+1301055]
Path('Diablo-Quarter-v0.8.1.gba').write_bytes(rom)
