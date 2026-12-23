from pathlib import Path
import hashlib,struct,subprocess,sys,os
p=Path(__file__).resolve().parent
exec((p/'repack.py').read_text())
assert hashlib.sha256(Path(glob.glob('r45/*.gba')[0]).read_bytes()).hexdigest()=='bd19fde3b49b76e0eb5362a7ced9af9b86976c1111823cc0823cf32134c6cd9f'
exec((p/'samples.py').read_text())
os.environ.update(ZIG_GLOBAL_CACHE_DIR='/tmp/quarter-zig-cache',ZIG_LOCAL_CACHE_DIR='/tmp/quarter-zig-local')
def zig(*args):subprocess.check_call([sys.executable,'-m','ziglang',*args],cwd=p)
zig('cc','-target','arm-freestanding-eabi','-mcpu=arm7tdmi','-c','attack.s','-o','attack.o')
zig('objcopy','-O','binary','attack.o','attack.bin')
assert "RELOCATION RECORDS FOR [.text]" not in subprocess.check_output(["xcrun","llvm-objdump","-r","attack.o"],cwd=p,text=True)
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
branch(0x403b4,sym['advance'],0xea1aeed3)
branch(0x1a2c898,sym['play'],0xe3a01000)
branch(0x1a2c430,sym['mix'],0xeab33ec0)
assert struct.unpack_from('<I',b,0x1a2c7a8)[0]==0xeab33df9
struct.pack_into('<I',b,0x1a2c7a8,0xe5924008)
assert len(b)==33554432
print(len(code),hashlib.sha256(b).hexdigest())
(p/'Quarter-R46-Attack.gba').write_bytes(b)
