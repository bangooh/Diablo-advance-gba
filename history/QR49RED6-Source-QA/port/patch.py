import struct,hashlib
from pathlib import Path
b=bytearray(Path('../Quarter-R48-Projection.gba').read_bytes())
assert hashlib.sha256(b).hexdigest()=='7802e6b2eca3df0b90ab13c845e77f266c7abff5520f697fa057be0e3bf84694'
sym={p[2]:int(p[0],16)-0x8000000 for line in Path('q.sym').read_text().splitlines() if len(p:=line.split())==3}
def w(a,x):struct.pack_into('<I',b,a,x)
def branch(a,t,op=0xea):
 if isinstance(t,str):t=sym[t]
 d=t-a-8
 assert not d%4 and abs(d)<0x2000000
 w(a,op<<24 | (d//4&0xffffff))
def call(a,t):branch(a,t,0xeb)
code=Path('code.bin').read_bytes()
assert len(code)<0x2f00
b[0x45c000:0x45c000+len(code)]=code
# Replace the ID checks at New Hero, load and save.
call(0x2ae5c,'check_id')
call(0x2c388,'check_id');w(0x2c38c,0xe3500000)
branch(0x2c390,0x2d0a8,0x0a);branch(0x2c394,0x2c470)
call(0x3c0f0,'check_id');w(0x3c0f4,0xe3500000)
branch(0x3c0f8,0x3d088,0x0a)
call(0x3c0fc,'preflight');w(0x3c100,0xe3700002)
branch(0x3c104,0x3c1e0,0x1a);w(0x3c108,0xe3a00000);branch(0x3c10c,0x3d088)
for a in (0x2ae70,0x2c470):call(a,'stable')
call(0x2db9c,'snapshot');w(0x2dba0,0xe3500000)
branch(0x2dba4,0x2e1f8,0x0a);branch(0x2dba8,0x2dbfc)
branch(0x2e68c,'record_hash')
branch(0x3d390,'write_slot')
lab=b'V0.8.1 R49\0'
b[0x45ef00:0x45ef00+len(lab)]=lab
w(0x6ce78,0x0845ef00)
assert len(b)==33554432
Path('../QR49RED6.gba').write_bytes(b)
print(hashlib.sha256(b).hexdigest())
