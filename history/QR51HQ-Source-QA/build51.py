from pathlib import Path
import struct,hashlib,subprocess,sys
b=bytearray(Path('QR50HQ.gba').read_bytes())
assert hashlib.sha256(b).hexdigest()=='fd217630e8446e1c5ff9ad359e59414b4589da9f96827c2c4064a5d32032d57d'
def asm(path,a,limit):
 subprocess.run(['arm-none-eabi-as',path+'.s','-o',path+'.o'],check=True)
 subprocess.run(['arm-none-eabi-objcopy','-O','binary',path+'.o',path+'.bin'],check=True)
 v=Path(path+'.bin').read_bytes()
 assert len(v)<=limit
 b[a:a+len(v)]=v
def put(a,v):struct.pack_into('<I',b,a,v)
def branch(a,t,bl=True):put(a,(0xeb000000 if bl else 0xea000000)|((t-a-8)//4&0xffffff))
tab=struct.unpack_from('<1024H',b,0x1042b4)
for i,x in enumerate(tab):
 n=x&15;y=tab[i>>n]
 if x<1024 and y<512 and n+(y&15)<=10:
  x=0x8000|((y>>4)<<10)|(x&1008)|(n+(y&15))
 struct.pack_into('<H',b,0x45d000+2*i,x)
asm('pair',0x2130,332)
if 'b' in sys.argv:
 asm('bounds',0x2274,172)
 put(0x1a2d204,0x0300100c)
if 't' in sys.argv:
 asm('tint',0x45d800,256)
 def iw(a):return a+0x1268
 for i in [0x59cc,0x59d4,0x59e4,0x5a14,0x5a88,0x5ad0,0x5b28,0x5da8,0x5dac]:
  a=iw(i);put(a,struct.unpack_from('<I',b,a)[0]+256)
 put(iw(0x59c4),0xe24ddf53)
 put(iw(0x5a04),0xe28ddf53)
 put(iw(0x5c2c),0xe51ff004)
 put(iw(0x5c30),0x0845d800)
if 'h' in sys.argv:exec(Path('hud.py').read_text())
b[0x45ef09]=49
Path(sys.argv[1]+'.gba').write_bytes(b)
