import ctypes as c,subprocess,sys
from pathlib import Path
L='/Applications/FlashGBX.app/Contents/Resources/res/libmgba-macos-arm64.dylib'
lib=c.CDLL(L)
assert c.c_char_p.in_dll(lib,'projectVersion').value==b'0.10.5'
symbols={l.split()[2]:int(l.split()[0],16) for l in subprocess.check_output(['nm',L]).decode().splitlines() if len(l.split())==3 and l[0]=='0'}
p=c.c_void_p;u=c.c_uint32
lib.GBACoreCreate.restype=p
lib.VFileOpen.restype=p
base=c.cast(lib.GBACoreCreate,p).value-symbols['_GBACoreCreate']
core=p(lib.GBACoreCreate())
def func(name,r,*a):
 addr=base+symbols['__GBACore'+name]
 assert addr.to_bytes(8,'little') in c.string_at(core,1536)
 f=c.CFUNCTYPE(r,p,*a)(addr)
 return lambda *args:f(core,*args)
assert func('Init',c.c_bool)()
lib.mCoreInitConfig(core,None)
pic=c.create_string_buffer(240*160*4)
func('SetVideoBuffer',None,p,c.c_size_t)(pic,240)
assert func('LoadROM',c.c_bool,p)(lib.VFileOpen(sys.argv[1].encode(),0))
func('Reset',None)()
size=func('StateSize',u)()
load=func('LoadState',c.c_bool,p)
save=func('SaveState',c.c_bool,p)
read=func('BusRead32',u,u)
key=func('SetKeys',None,u)
frame=func('RunFrame',None)
step=func('Step',None)
def state():
 b=c.create_string_buffer(size); assert save(b);return b.raw
def reset(b):
 assert len(b)==size and load(b)
if __name__=='__main__':
 reset(Path('raw').read_bytes())
 print(size,hex(read(0x2025f98)),hex(read(0x2025fb4)))
 key(16)
 for i in range(480):frame()
 print(hex(read(0x2025f98)),hex(read(0x2025fb4)))
