from pathlib import Path
import hashlib,struct
b=bytearray(Path('QR67B.gba').read_bytes())
assert hashlib.sha256(b).hexdigest()=='f14bdbb7947f991bd2f4956da25be049d460a0ec32400823e4d88428d5070270'
sym={p[2]:int(p[0],16) for l in Path('sym').read_text().splitlines() if len(p:=l.split())==3}
def word(i):return struct.unpack_from('<I',b,i)[0]
for a in (0x2ae5c,0x2c388,0x3c0f0,0x3c0fc,0x2ae70,0x2c470,0x2db9c,0x2e68c,0x3d390):
 dest=a+8+((word(a)&0xffffff)<<2)
 assert not 0x45c000<=dest<0x45ce08
for a,n in [(0x214ec,"dungeon_hook"),(0x21568,"dungeon_hook"),(0x401a0,'ai_gate'),(0x40e10,'hit_gate'),(0x28e70,'stairs_gate'),(0x512b8,'body_hook'),(0x512c0,'body_hook'),(0x3c0d4,'save_guard'),(0x2b234,'open_hook'),(0x26d90,'update_hook'),(0x6c8a0,'draw_hook')]:
 dest=sym[n]-0x8000000
 print(hex(a),hex(word(a)),n)
 struct.pack_into('<I',b,a,((0xea if n in ('save_guard','ai_gate','hit_gate','stairs_gate') else 0xeb)<<24)|((dest-a-8)//4&0xffffff))
code=Path('lobby.bin').read_bytes()
assert len(code)<=0x1300
assert sym['game_hook']==0x9aab650
sync=Path('sync.bin').read_bytes()
assert len(sync)<=0xe08
b[0x45c000:0x45c000+len(sync)]=sync
b[0x1aab600:0x1aab600+len(code)]=code
b[0x45ef08:0x45ef0a]=b"70"
Path('QR70Motion.gba').write_bytes(b)
