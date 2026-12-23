import struct,subprocess as sp,hashlib
from pathlib import Path
b=bytearray(Path('QR63Move.gba').read_bytes())
assert hashlib.sha256(b).hexdigest()=='2dbe52de1bf4cbc6284380268f1e2aad73e120c890a18c0bd7b5a8976bfec26b'
def run(s):return sp.check_output(('arm-none-eabi-'+s).split())
run('gcc -mthumb -mcpu=arm7tdmi -Os -ffreestanding -fno-builtin -nostdlib -Wl,-Ttext=0x0845bd00,-e,tick entry.s scan.c -o scan.elf')
run('objcopy -O binary -j .text scan.elf scan.bin')
code=Path('scan.bin').read_bytes()
print(len(code))
assert len(code)<=768
b[0x45bd00:0x45bd00+len(code)]=code
def branch(a,t,op=0xeb):struct.pack_into('<I',b,a,(op<<24)|(((t-a-8)//4)&0xffffff))
branch(0x26d90,0x45bd00)
branch(0x2ae5c,0x45bd08)
struct.pack_into('<I',b,0x2ae60,0xe3a04000)
branch(0x2ae64,0x2ae7c,0xea)
b[0x45ef08:0x45ef0a]=b'64'
Path('QR64Title.gba').write_bytes(b)
