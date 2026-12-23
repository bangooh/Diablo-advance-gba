from pathlib import Path
import struct,subprocess,os,sys,hashlib
b=bytearray(Path('r41/Quarter-R41-NPC-Lamp.gba').read_bytes())
assert hashlib.sha256(b).hexdigest()=='0e5b17464cb769efa785c2d59a34984235f43ce6bf2bf7ddc74d002ef14680d1'
def put(a,v):struct.pack_into('<I',b,a,v)
os.environ.update(ZIG_GLOBAL_CACHE_DIR='/tmp/quarter-zig-cache',ZIG_LOCAL_CACHE_DIR='/tmp/quarter-zig-local')
def zig(a):subprocess.check_call([sys.executable,'-m','ziglang']+a.split())
zig('cc -target arm-freestanding-eabi -mcpu=arm7tdmi -marm -O2 -g -fno-builtin -nostdlib -Wl,-T,r42/link.ld -Wl,-e,check r42/entry.s r42/fast.c -o r42/fast.elf '+' '.join(sys.argv[1:]))
zig('objcopy -O binary r42/fast.elf r42/fast.bin')
sy={s[2]:int(s[0],16)-0x8000000 for l in subprocess.check_output(['xcrun','nm','r42/fast.elf']).decode().splitlines() if len(s:=l.split())==3}
code=Path('r42/fast.bin').read_bytes()
print(len(code),sy)
assert len(code)<=2048
b[0x6fbe78:0x6fbe78+len(code)]=code
for a in '30e0 3590 3a2c 3c2c 3e28 4418 4814 49b4 5528 559c 58fc 5ac4 56c4c 57078 5716c 577b8'.split():
 i=int(a,16);assert b[i]==123;b[i]=121
assert b[0x31b0]==124;b[0x31b0]=122
def jump(a,n,link=True):
 t=sy[n] if isinstance(n,str) else n
 put(a,(0xeb000000 if link else 0xea000000)|(((t-a-8)//4)&0xffffff))
jump(0x20bfc,'check');jump(0x20c00,0x20c48,False)
jump(0x20ec8,'transfer')
jump(0x215bc,'magic')
jump(0x5c630,'flame',False)
put(0x52ef4,0xe3a00012) # route lightning through shared projection then arc
jump(0x52dd8,'spark',False)
import pickle
for a,ids,data,scale in pickle.load(open('r42/combined','rb')):
 b[a:a+len(data)]=data
 for i in ids:
  struct.pack_into('<I',b,0xb89e4+16*i,a-0x71ba78)
  struct.pack_into('<H',b,0xfbc64+2*i,32768+len(data))
put(0x61548,0xe1d5c0b6)
put(0x6155c,0xe1d510b4)
zig("cc -target arm-freestanding-eabi -mcpu=arm7tdmi -c r42/span.s -o r42/span.o")
zig("objcopy -O binary r42/span.o r42/span.bin")
sp=Path("r42/span.bin").read_bytes()
assert len(sp)<=0x1f0
b[0x7f30:0x7e04+len(sp)]=sp[0x12c:]
raw=int(next(l.split()[0] for l in subprocess.check_output(['xcrun','nm','r42/span.o']).decode().splitlines() if l.endswith(' raw')),16)+0x7e04
jump(0x70c0,0x7f30)
put(0x7eac,0x9a000000|((raw-0x7eac-8)//4))
put(0x7eb0,0xe1a00000)
exec(open('r42/spit.py').read())
Path('r42/test42.gba').write_bytes(b)
