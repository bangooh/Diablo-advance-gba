import struct,os,hashlib,subprocess,sys
from pathlib import Path
b=bytearray(Path('r38/r38.gba').read_bytes())
assert hashlib.sha256(b).hexdigest()=='f3e0bc3e0523aa69ea012cadf95a10b82e87fd171fff81e771a1651d9811bf3f'
def put(i,v):struct.pack_into('<I',b,i,v)
os.environ.update(ZIG_GLOBAL_CACHE_DIR='/tmp/quarter-zig-cache',ZIG_LOCAL_CACHE_DIR='/tmp/quarter-zig-local')
def zig(args):subprocess.check_call([sys.executable,'-m','ziglang']+args.split())
exec(Path('r40/art.py').read_text())
names=' '.join('-DNAME%d=%s'%(i,hex(p)) for i,p in enumerate(struct.unpack_from('<5I',b,0x284330)))
zig('cc -target arm-freestanding-eabi -mcpu=arm7tdmi -marm -Oz -g -fno-builtin -nostdlib -Wl,-T,r40/link.ld -Wl,-e,step r40/hooks.s r40/patch.c -o r40/patch.elf '+names)
zig('objcopy -O binary r40/patch.elf r40/patch.bin')
sy={s[2]:int(s[0],16) for l in subprocess.check_output(['xcrun','nm','r40/patch.elf']).decode().splitlines() if len(s:=l.split())==3}
code=Path('r40/patch.bin').read_bytes()
assert len(code)<=3072
b[0x6fc678:0x6fc678+len(code)]=code
for a in '30e0 3590 3a2c 3c2c 3e28 4418 4814 49b4 5528 559c 58fc 5ac4 56c4c 57078 5716c 577b8'.split():
 i=int(a,16);assert b[i]==126;b[i]=123
assert b[0x31b0]==127;b[0x31b0]=124
for i,n in [(0x29e4c,'step'),(0x27014,'keys'),(0x2659c,'draw'),(0x67ea4,'icon'),(0x666e4,'row'),(0x3cec8,'stash'),(0x2cb48,'restore')]:
 op=0xea000000 if n=='draw' else 0x0b000000 if n=='icon' else 0xeb000000
 put(i,op|((sy[n]-0x8000008-i)//4))
put(0x66804,sy['names'])
assert b[0x666d8]==5
b[0x666d8]=7
Path('r40/Quarter-R40-Skills-AutoPotion.gba').write_bytes(b)
print(len(code),len(b),hashlib.sha256(b).hexdigest())
