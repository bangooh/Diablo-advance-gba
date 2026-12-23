import hashlib,struct,subprocess as sp
from pathlib import Path
b=bytearray(Path('QR62Slot.gba').read_bytes())
assert hashlib.sha256(b).hexdigest()=='f2143f872118445fe641c2361b2758663c50b375fb207186c7a727fac65691b3'
def run(cmd):return sp.check_output(('arm-none-eabi-'+cmd).split()).decode()
off=0x45b400
run('gcc -mcpu=arm7tdmi -marm -Os -ffreestanding -fno-builtin -nostdlib -Wl,-Ttext=0x0845b400,-e,manual r63/move.c -o move.elf')
run('objcopy -O binary -j .text move.elf move.bin')
code=Path('move.bin').read_bytes()
assert off>=0x457d70+12888 and off+len(code)<=0x45b500
b[off:off+len(code)]=code
sym={x[2]:int(x[0],16)-0x8000000 for l in run('nm move.elf').splitlines() if len(x:=l.split())==3}
for a,name,old in [(0x249f8,'manual',0xeb0016a1),(0x24af8,'approach',0xeb0013b1)]:
 assert struct.unpack_from('<I',b,a)[0]==0xeb000000|(((sym[name]-a-8)//4)&0xffffff)
 struct.pack_into('<I',b,a,0xeb000000|(((sym[name]-a-8)//4)&0xffffff))
b[0x45ef08:0x45ef0a]=b'63'
Path('QR63Move.gba').write_bytes(b)
