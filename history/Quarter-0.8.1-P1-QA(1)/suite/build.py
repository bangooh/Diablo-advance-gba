from pathlib import Path
import hashlib,struct,subprocess
b=bytearray(next(Path('.').glob('*P0.gba')).read_bytes())
assert hashlib.sha256(b).hexdigest()=='b0823ac51bd2b2cc9a0e24cc83ece45d8b5adb5cfcceb2a5a161a9f72430ef3f'
subprocess.run('arm-none-eabi-as -mcpu=arm7tdmi suite/span.s -o span.o'.split(),check=True)
subprocess.run('arm-none-eabi-objcopy -O binary -j .text span.o span.bin'.split(),check=True)
code=Path('span.bin').read_bytes()
p=0x1a2d200
assert len(code)<512 and not any(b[p:p+len(code)])
b[p:p+len(code)]=code
h=0x39820
struct.pack_into('<II',b,h,0xeb000000|((p-h-8)//4),0xea000000|((0x398ac-h-12)//4))
assert b[0x750d8:0x750f3]==b"Weapon needs another class\0"
b[0x750d8:0x750f3]=b"Wrong class".ljust(27,b"\0")
Path('Diablo-Quarter-v0.8.1-P1.gba').write_bytes(b)
print(hashlib.sha256(b).hexdigest())
