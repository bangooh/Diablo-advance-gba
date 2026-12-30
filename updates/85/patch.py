from pathlib import Path
import hashlib,struct,subprocess,sys
rom=bytearray(Path(sys.argv[1] if len(sys.argv)>1 else 'Diablo-Advance-R84.gba').read_bytes())
assert hashlib.sha256(rom).hexdigest()=='59bcf3b24be73a1dbeb51804c89b989f6c49f88134f2f87e709cdae2bb33b745'
subprocess.run(['arm-none-eabi-as','-mcpu=arm7tdmi','priority.s','-o','priority.o'],check=True)
subprocess.run(['arm-none-eabi-objcopy','-j','.text','-O','binary','priority.o','priority.bin'],check=True)
code=Path('priority.bin').read_bytes()
a,b=0x286e8,0x1a2de40
assert b+len(code)<=0x1a2dffc and not any(rom[b:b+len(code)])
assert struct.unpack_from('<I',rom,a)[0]==0xe59f0144
assert struct.unpack_from('<I',rom,0x28834)[0]==0x02028a18
struct.pack_into('<I',rom,a,0xea000000+((b-a-8)//4))
rom[b:b+len(code)]=code
Path('game.gba').write_bytes(rom)
print(len(code),hashlib.sha256(rom).hexdigest())
