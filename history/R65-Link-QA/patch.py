from pathlib import Path
import hashlib,struct
b=bytearray(Path('QR64Title.gba').read_bytes())
assert hashlib.sha256(b).hexdigest()=='ed1e8349a4dfd8d180bc2c96620b517177eee52ba6113837c4eee4acb15924c8'
sym={p[2]:int(p[0],16) for l in Path('sym').read_text().splitlines() if len(p:=l.split())==3}
def word(i):return struct.unpack_from('<I',b,i)[0]
for a in (0x2ae5c,0x2c388,0x3c0f0,0x3c0fc,0x2ae70,0x2c470,0x2db9c,0x2e68c,0x3d390):
 dest=a+8+((word(a)&0xffffff)<<2)
 assert not 0x45c000<=dest<0x45ce08
for a,n in [(0x2b234,'open_hook'),(0x26d90,'update_hook'),(0x6c8a0,'draw_hook')]:
 dest=sym[n]-0x8000000
 print(hex(a),hex(word(a)),n)
 struct.pack_into('<I',b,a,0xeb000000|((dest-a-8)//4&0xffffff))
code=Path('lobby.bin').read_bytes()
assert len(code)<=0xe08
b[0x45c000:0x45c000+len(code)]=code
b[0x45ef08:0x45ef0a]=b'65'
Path('QR65Link.gba').write_bytes(b)
