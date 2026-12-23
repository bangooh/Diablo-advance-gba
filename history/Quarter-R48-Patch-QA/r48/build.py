from pathlib import Path
import hashlib,struct,subprocess,sys,os
p=Path(__file__).resolve().parent
b=bytearray((p.parent/'r47/Quarter-R47-Hit-Death.gba').read_bytes())
assert hashlib.sha256(b).hexdigest()=='bbbee54a92ba10007f1ae450b5b97896e23763f5690e40089448a8bf1f5901da'
os.environ.update(ZIG_GLOBAL_CACHE_DIR='/tmp/quarter-zig-cache',ZIG_LOCAL_CACHE_DIR='/tmp/quarter-zig-local')
def zig(*args):subprocess.check_call([sys.executable,'-m','ziglang',*args],cwd=p)
def asm(name):
 zig('cc','-target','arm-freestanding-eabi','-mcpu=arm7tdmi','-c',name+'.s','-o',name+'.o')
 zig('objcopy','-O','binary',name+'.o',name+'.bin')
 assert 'RELOCATION RECORDS FOR [.text]' not in subprocess.check_output(['xcrun','llvm-objdump','-r',name+'.o'],cwd=p,text=True)
 return (p/(name+'.bin')).read_bytes()
a=0x45f000
code=asm('proj')
assert a+len(code)<=0x45fe80 and a>=0x455e50+996*8
b[a:a+len(code)]=code
struct.pack_into('<I',b,0x22d98,0xea000000|((a-0x22da0)//4))
if 'floor' not in sys.argv:
 w=asm('wall')
 assert len(w)==0x234
 off=0x1568+0x28
 assert b[off:off+4]==w[:4]
 b[off:off+0x118]=w[:0x118]
print(hashlib.sha256(b).hexdigest())
(p/'Quarter-R48-Projection.gba').write_bytes(b)
