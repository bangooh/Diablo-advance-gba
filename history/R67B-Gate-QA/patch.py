from pathlib import Path
import hashlib,struct
rom=bytearray(Path('QR67World.gba').read_bytes())
assert hashlib.sha256(rom).hexdigest()=='44b1162fc9c127a0290a4e0df2c1eb4138fcfc4ee93fd34c4245652c5edfa065'
def patch(a,v,old):
 assert struct.unpack_from('<I',rom,a)[0]==old
 struct.pack_into('<I',rom,a,v)
code=Path('gate.bin').read_bytes()
base=0x1aac900
assert base+len(code)<0x1aaccb4 and not any(rom[base:base+len(code)])
rom[base:base+len(code)]=code
patch(0x20a44,0xeb000000|((base-0x20a4c)//4),0xeb6a2b01)
patch(0x2ea64,0xe3a02039,0xe3a0203a)
# Keep the proximity test and HUD aligned with the new stair tile.
patch(0x1ffb6bc,0xe2422dde,0xe2422de2)
patch(0x1ffb6cc,0x93a0cde6,0x93a0cdea)
Path('QR67B.gba').write_bytes(rom)
