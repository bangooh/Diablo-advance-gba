from pathlib import Path
import hashlib,subprocess,sys
rom=bytearray(Path(sys.argv[1]).read_bytes())
if hashlib.sha256(rom).hexdigest()!='58f820bf1561696aeffe3532691f3c2a1985ba9b22edeb3d3bf2f70f5dad542c':raise ValueError('Requires P3 R5')
def patch(name,base,changes):
 subprocess.run(['arm-none-eabi-as','-mcpu=arm7tdmi',name+'.s','-o',name+'.o'],check=True)
 subprocess.run(['arm-none-eabi-objcopy','-O','binary',name+'.o',name+'.bin'],check=True)
 code=Path(name+'.bin').read_bytes()
 for lo,hi in changes:
  assert hi<=len(code)
  rom[base+lo:base+hi]=code[lo:hi]
patch('cache',0,[(0x30cb0,0x30cb4),(0x38ce4,0x38d34),(0x38dfc,0x38e00),(0x38f0c,0x38f20),(0x38f24,0x38fb0),(0x390d8,0x390e0),(0x39828,0x39858),(0x3a37c,0x3a380)])
Path('Diablo-Quarter-v0.8.1-P3-R6.gba').write_bytes(rom)
print(hashlib.sha256(rom).hexdigest())
