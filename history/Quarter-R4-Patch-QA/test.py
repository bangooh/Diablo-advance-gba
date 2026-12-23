from pathlib import Path
import struct
b=bytearray(next(Path('.').glob('*Greetings-R4.gba')).read_bytes())
code=Path('test.bin').read_bytes()
p=0x1ffec00
assert not any(b[p:p+len(code)])
b[p:p+len(code)]=code
struct.pack_into('<I',b,0x20a44,0xeb000000|((p-0x20a4c)//4))
Path('test.gba').write_bytes(b)
