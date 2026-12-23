from pathlib import Path
from pcm import *
import hashlib,struct,subprocess
rom=bytearray(Path('Diablo-Quarter-v0.93-Sight.gba').read_bytes())
assert hashlib.sha256(rom).hexdigest()=='f39523564d5e476609325e037b5fa2f154d22ad51c2d5d41cf2e7b62eaa22551'
def put(a,v):struct.pack_into('<I',rom,a,v&0xffffffff)
def branch(a,b,link=False):
 d=b-a-8
 assert -2**25<=d<2**25 and d%4==0
 put(a,(0xeb000000 if link else 0xea000000)|((d//4)&0xffffff))
base=0x18ebf98
def norm(x,rms):
 z=x-x.mean()
 return np.rint(100*np.tanh(z*rms/(100*z.std()))).astype('i1').tobytes()
N=1<<18
for i,(name,start) in enumerate(zip(names,[0,0,34,4,11,12])):
 x=convert(name+'.wav')[start*6144:][:N+6144]
 t=np.linspace(0,1,6144)
 x[:6144]=x[:6144]*t+x[N:]*(1-t)
 rom[base+i*N:base+(i+1)*N]=norm(x[:N],14)
rom[base+6*N:base+6*N+256]=bytes(256)
table=0x1ff1000
rom[table:table+136]=rom[0x8ef48:0x8ef48+136]
put(0x2a170,0x8000000+table)
for i,n in enumerate(['Titlemov','Titlslct']):
 p=0x1ff1400+i*0x4000
 y=norm(convert(n+'.wav'),29)
 assert len(y)<8192
 rom[p:p+16384]=y+bytes(16384-len(y))
 put(table+8*(17+i),p-base);put(table+8*(17+i)+4,len(y))
# Clear the extra state at boot. The original player uses offsets relative to the track base.
put(0x124,0x203fe88)
put(0x20504,-N);put(0x20508,N-1);put(0x26d20,N-1)
put(0x207d4,0xe3a02710);put(0x207e4,0xe1a00000)
for a,p,r in [(0x20780,0x1ff0400,2),(0x26c64,0x1ff0420,1)]:
 branch(a,p)
 put(p,0xe59f0004|(r<<12));put(p+4,0xe5900000|(r<<16)|(r<<12))
 branch(p+8,a+4);put(p+12,0x203fe80)
# The initial start runs before the first tick.
put(0x1ff0404,0xe5922000)
put(0x1ff0408,0xe3520000)
put(0x1ff040c,0x059f2008)
branch(0x1ff0410,0x20784)
put(0x1ff0400,0xe59f200c)
put(0x1ff0414,0x203fe80);put(0x1ff041c,0x8000000+base)
subprocess.run('arm-none-eabi-gcc -mcpu=arm7tdmi -marm -Os -ffreestanding -nostdlib -Wl,-Ttext=0x09ff0500,-e,tick sound.c -o audio.elf && arm-none-eabi-objcopy -O binary audio.elf code.bin',shell=True,check=True)
code=Path('code.bin').read_bytes()
assert len(code)<0xb00
rom[0x1ff0500:0x1ff0500+len(code)]=code
branch(0x20a44,0x1ff0500,True)
assert len(rom)==33554432
Path('Diablo-Quarter-v0.93-Audio-R1.gba').write_bytes(rom)
