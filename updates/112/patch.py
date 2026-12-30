from pathlib import Path
import struct,hashlib
d=bytearray(Path('R97.gba').read_bytes())
assert hashlib.sha256(d).hexdigest()=='9deea2f008e12559b18a0dc76342ca2fda0e81ac88609c91941c677c12e04cde'
from compress import d
s={l[2]:int(l[0],16) for l in map(str.split,open('nm')) if len(l)==3}
e=Path('extra.bin').read_bytes();assert len(e)<=0x92e;d[0x23b040:0x23b040+len(e)]=e
struct.pack_into('<HHI',d,0x238d88,0x4b00,0x4718,s['sprite99']|1)
p=Path('patch.bin').read_bytes()
assert s['finish']<=0x203fc5c and len(p)<=5290 and d[0x23bbac:0x23d056]==b'\xff'*5290
d[0x23bbac:0x23bbac+len(p)]=p
for a,n in [(0xc52c,'wait'),(0xc15c,'setup'),(0xc30c,'title'),(0xbacc,'pump'),(0xbbb6,'post'),(0xb8fc,'stop')]:
 a+=0x1aa0000
 struct.pack_into('<HH',d,a,0x4b00+(a%4)//2,0x4718)
 struct.pack_into('<I',d,(a+7)&~3,s[n+'Gate']|1)
exec(Path("hooks").read_text())
Path('game.gba').write_bytes(d)
print(hashlib.sha256(d).hexdigest())
