import hashlib,struct,subprocess as sp,re
from pathlib import Path as P
b=bytearray(P('QR70Motion.gba').read_bytes())
assert hashlib.sha256(b).hexdigest()=='dce2dab75179dea9a55445acebc8b8c594a902e448207132e06b8eb2235273e7'
assert b[0x280010:0x280290]==bytes(map(int,re.findall(r'\d+',P('info_font.h').read_text().split('=')[1])))
def run(s):sp.run(('arm-none-eabi-'+s).split(),check=True)
run('gcc -mcpu=arm7tdmi -marm -Os -ffreestanding -fno-builtin -nostdlib -Wl,-Ttext=0x0845afc0,-e,render font.c -o font.elf')
run('objcopy -O binary font.elf font.bin')
code=P('font.bin').read_bytes()
print('bytes',len(code))
assert len(code)<=1088
b[0x45afc0:0x45afc0+len(code)]=code
# R70 panel has completed its background and border refresh.
# fb at [sp], 5 x 23 character lines at sp+60, line count at sp+56.
struct.pack_into('<5I',b,0x4585b0,0xe59d0000,0xe28d103c,0xe59d2038,0xeb000000|((0x45afc0-0x4585bc-8)//4),0xea000000|((0x4585ec-0x4585c0-8)//4))
b[0x45ef08:0x45ef0a]=b'71'
P('QR71Font.gba').write_bytes(b)
