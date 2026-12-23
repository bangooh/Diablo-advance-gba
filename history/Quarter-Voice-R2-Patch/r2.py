from pathlib import Path
import struct,subprocess,hashlib
from pcm import *
rom=bytearray(Path('Diablo-Quarter-v0.93-Audio-R1.gba').read_bytes())
assert hashlib.sha256(rom).hexdigest()=='baf032c4cd5d526fe200895325b2f3132f49c7fbfe4dae07f0b3265262265b72'
def put(a,v):struct.pack_into('<I',rom,a,v&0xffffffff)
def branch(a,b,link=False):
 d=b-a-8
 assert -2**25<=d<2**25 and d%4==0
 put(a,(0xeb000000 if link else 0xea000000)|((d//4)&0xffffff))
base=0x18ebf98
N=0x36000
for i in range(6):
 # Retain the R1 first 36 seconds, with the new tail fading back into the opening.
 p=base+i*0x40000
 x=np.frombuffer(rom[p:p+N],dtype='i1').astype(float)
 t=np.linspace(0,1,1536)
 x[-1536:]*=1-t;x[:1536]*=t
 rom[base+i*N:base+(i+1)*N]=np.rint(x).astype('i1').tobytes()
put(0x20504,-N);put(0x20508,N-1);put(0x26d20,N-1)
put(0x207d4,0xe3a02a36) # mov r2,#0x36000
put(0x124,0x203fea0)
table=0x1ff1000
p=base+6*N+512
limit=base+1629504
rom[p-512:limit]=bytes(limit-p+512)
rom[0x1ff1400:]=bytes(0xec00)
def audio(n):
 x=convert(n+'.wav')
 x-=x.mean()
 idx=np.where(abs(x)>abs(x).max()*.015)[0]
 x=x[max(0,idx[0]-42):idx[-1]+200]
 x[:16]*=np.linspace(0,1,16)
 x[-64:]*=np.linspace(1,0,64)
 return x/x.std()
def pack(i,x,gain):
 global p,limit
 buf=np.rint(105*np.tanh(x*gain/105)).astype('i1').tobytes()
 size=(len(buf)+15)//16*16+5120
 if p+size>limit and limit<len(rom):p=0x1ff1400;limit=len(rom)
 assert p+size<=limit,(hex(p),size)
 put(table+8*i,p-base);put(table+8*i+4,len(buf))
 rom[p:p+len(buf)]=buf
 print(i,hex(p),len(buf))
 p+=size
for c in range(3):
 for j,n in enumerate([69,70,71]):
  voice=audio(f'{c}-{n}')
  impact=audio(['Bhit','Bhit1'][j%2])[:1400]
  impact[-384:]*=np.linspace(1,0,384)
  mix=np.pad(voice,(146,0))
  mix[:len(impact)]+=impact*.58
  pack(19+2*c+j if j<2 else 25+c,mix,30)
 for j,n in enumerate([97,96,98,99]):
  pack(28+4*c+j,audio(f'{c}-{n}'),26)
for i,n in enumerate(['Titlemov','Titlslct']):pack(17+i,audio(n),23)
subprocess.run('arm-none-eabi-gcc -mcpu=arm7tdmi -marm -Os -ffreestanding -nostdlib -Wl,-Tvoice.ld voice.c -o voice.elf && arm-none-eabi-objcopy -O binary voice.elf voice.bin',shell=True,check=True)
symbols={s[2]:int(s[0],16)-0x8000000 for l in subprocess.check_output(['arm-none-eabi-nm','voice.elf'],text=True).splitlines() if len(s:=l.split())==3}
code=Path('voice.bin').read_bytes()
assert len(code)<0xb00 and symbols['tick']==0x1ff0500
rom[0x1ff0500:0x1ff0500+len(code)]=code
put(0x1ff0440,0xe59f1000);branch(0x1ff0444,0x2a03c);put(0x1ff0448,0x2025fb8)
branch(0x2a038,symbols['gate']);branch(0x3f4dc,symbols['hit'],True)
assert len(rom)==33554432
Path('Diablo-Quarter-v0.93-Voice-R2.gba').write_bytes(rom)
