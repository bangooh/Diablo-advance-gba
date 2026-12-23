from pathlib import Path
import hashlib,struct
b=bytearray(Path('QR66Town.gba').read_bytes())
assert hashlib.sha256(b).hexdigest()=='8fafcac7d73714496cddf24c8999dcadf1d3fc3deed84f146096c49edbd1f7d8'
sym={p[2]:int(p[0],16) for l in Path('sym').read_text().splitlines() if len(p:=l.split())==3}
def word(i):return struct.unpack_from('<I',b,i)[0]
for a in (0x2ae5c,0x2c388,0x3c0f0,0x3c0fc,0x2ae70,0x2c470,0x2db9c,0x2e68c,0x3d390):
 dest=a+8+((word(a)&0xffffff)<<2)
 assert not 0x45c000<=dest<0x45ce08
for a,n in [(0x214ec,"dungeon_hook"),(0x21568,"dungeon_hook"),(0x20a44,'game_hook'),(0x512b8,'body_hook'),(0x512c0,'body_hook'),(0x3c0d4,'save_guard'),(0x2b234,'open_hook'),(0x26d90,'update_hook'),(0x6c8a0,'draw_hook')]:
 dest=sym[n]-0x8000000
 print(hex(a),hex(word(a)),n)
 struct.pack_into('<I',b,a,((0xea if n=='save_guard' else 0xeb)<<24)|((dest-a-8)//4&0xffffff))
code=Path('lobby.bin').read_bytes()
assert len(code)<=0x16b4
assert not any(b[0x1aab600:0x1aab600+len(code)])
b[0x1aab600:0x1aab600+len(code)]=code
b[0x45ef08:0x45ef0a]=b"67"
Path('QR67World.gba').write_bytes(b)
