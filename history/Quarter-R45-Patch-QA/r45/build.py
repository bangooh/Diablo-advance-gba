from pathlib import Path
import hashlib,struct,subprocess,sys,os
p=Path(__file__).resolve().parent
b=bytearray(Path(sys.argv[1] if len(sys.argv)>1 else 'r43/Quarter-R43-StableView.gba').read_bytes())
assert hashlib.sha256(b).hexdigest()=='0322c5352579c247cfbbdefc49505733cfa5e649e84079c625c90a56ef4ed7cf'
os.environ.update(ZIG_GLOBAL_CACHE_DIR='/tmp/quarter-zig-cache',ZIG_LOCAL_CACHE_DIR='/tmp/quarter-zig-local')
def zig(*args):subprocess.check_call([sys.executable,'-m','ziglang',*args],cwd=p)
zig('cc','-target','arm-freestanding-eabi','-mcpu=arm7tdmi','-c','attack.s','-o','attack.o')
zig('objcopy','-O','binary','attack.o','attack.bin')
code=(p/'attack.bin').read_bytes()
addr=0x6fbf08
assert addr+len(code)<=0x6fc370
b[addr:addr+len(code)]=code
sym={x[2]:int(x[0],16)+addr for l in subprocess.check_output(['xcrun','nm','attack.o'],cwd=p,text=True).splitlines() if len(x:=l.split())==3}
def branch(a,t,old,link=False):
 assert struct.unpack_from('<I',b,a)[0]==old
 d=t-a-8
 assert d%4==0 and -(1<<25)<=d<(1<<25)
 struct.pack_into('<I',b,a,(0xeb000000 if link else 0xea000000)|((d//4)&0xffffff))
branch(0x403b4,sym['advance'],0xe5c7101e)
assert struct.unpack_from("<I",b,0x40628)[0]==0xebffe48a
struct.pack_into("<I",b,0x40628,0xe1a00006)
branch(0x406c4,0x444a8,0xeb7eee8d,True)
branch(0x1a2c430,sym['mix'],0xe92d4ff0)
branch(0x1a2c7a8,sym['queue'],0xe5924008)
if (p/'graphics.py').exists():exec((p/'graphics.py').read_text())
print(hashlib.sha256(b).hexdigest())
(p/'Quarter-R45-Visual-Audio.gba').write_bytes(b)
