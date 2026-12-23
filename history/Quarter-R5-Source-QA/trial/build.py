from pathlib import Path
import hashlib,subprocess,sys
rom=bytearray(Path(sys.argv[1]).read_bytes())
if hashlib.sha256(rom).hexdigest()!='f378c84e07650ba3c7f93370b6ae94c02afcbccc6f369eb7dc62f4f26a7ddd29':raise ValueError('Requires P3 R3')
def patch(name,base,changes):
 subprocess.run(['arm-none-eabi-as','-mcpu=arm7tdmi',name+'.s','-o',name+'.o'],check=True)
 subprocess.run(['arm-none-eabi-objcopy','-O','binary',name+'.o',name+'.bin'],check=True)
 code=Path(name+'.bin').read_bytes()
 for lo,hi in changes:
  assert hi<=len(code)
  rom[base+lo:base+hi]=code[lo:hi]
patch("sprites",0x1268,[(0x5e0c,0x5e5c)])
patch("decode",0x1268,[(0xec8,0x10b8)])
import struct
struct.pack_into("<I",rom,0x1a2d204,0x3001014)
Path('Diablo-Quarter-v0.8.1-P3-R5.gba').write_bytes(rom)
print(hashlib.sha256(rom).hexdigest())
