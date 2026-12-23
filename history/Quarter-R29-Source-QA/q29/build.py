from pathlib import Path
import subprocess,struct,hashlib
b=bytearray(Path('r28.gba').read_bytes())
assert hashlib.sha256(b).hexdigest()=='b6e5f8249739fd12911540a3737cd53919dea83045fd27b4d90e38f42c2b2ab7'
subprocess.run(['bash','q29/compile.sh'],check=True)
for a,n,end in [(0x1ffb540,'one',0x1ffba00),(0x1ffbc80,'two',0x1ffc200)]:
 d=Path('q29/'+n+'.bin').read_bytes()
 assert a+len(d)<=end and not any(b[a:a+len(d)])
 b[a:a+len(d)]=d
def put(a,x):struct.pack_into('<I',b,a,x)
def jump(a,t):put(a,0xea000000|(((t-a-8)//4)&0xffffff))
jump(0x2a584,0x1ffb540);jump(0x2451c,0x1ffb55c)
for p,r in [(0x29314,0),(0x28f64,9),(0x2921c,7)]:
 put(p,0xe3a00b7e|(r<<12));put(p+4,0xe1a00000)
jump(0x5eb08,0x1ffb5d0)
jump(0x29264,0x1ffb574);put(0x29200,0xe3520b7e)
put(0x291f8,0xe3520b7e)
put(0x1a2ba98,129024)
# The tomb uses the ordinary raised stair. Read its actual landing instead of the old point behind it.
put(0x291b4,0xe1a00002)
put(0x29258,0xe1a00000)
Path('r29.gba').write_bytes(b)
print(hashlib.sha256(b).hexdigest())
