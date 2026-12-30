import sys,hashlib,struct
from pathlib import Path
b=bytearray(Path(sys.argv[1]).read_bytes())
assert hashlib.sha256(b).hexdigest()=='a9a386c86ff593e76691534ee1e0519b1365acca85750a79e2f898f29520d41f'
def symbols(n):return {p[2]:int(p[0],16) for p in map(str.split,open(n)) if len(p)==3}
s=symbols('nm');old=symbols('base.nm')
for k in old:
 if k.endswith("Gate") or old[k]>>24==2:assert s[k]==old[k],k
c=symbols('sym')
for k,v in dict(next=0x9a2d2ac,dequeue=0x9a2d318,recvMob=0x845c000,sendMob=0x845c2b4).items():assert c[k]==v
for n,a,end in [('sync',0x45c000,0x45c690),('patch',0x23bbac,0x23d056),('pump',0x19cf28,0x19d55c)]:
 data=Path(n+'.bin').read_bytes()
 assert a+len(data)<=end,(n,len(data))
 b[a:a+len(data)]=data
assert struct.unpack_from("<I",b,0x1aac7a0)[0]==0x845c901
struct.pack_into("<I",b,0x1aac7a0,s["flare"]|1)
Path('game.gba').write_bytes(b)
print(hashlib.sha256(b).hexdigest())
