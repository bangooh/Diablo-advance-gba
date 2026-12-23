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
patch('render',0x1268,[(0x440,0x554),(0x6978,0x6a08),(0x6a1c,0x6b38)])
patch('clear',0,[(0x20d3c,0x20d74),(0x20d88,0x20dbc)])
Path('Diablo-Quarter-v0.8.1-P3-R4.gba').write_bytes(rom)
print(hashlib.sha256(rom).hexdigest())
