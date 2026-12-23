from pathlib import Path
from hashlib import sha256
import struct
b=bytearray(Path('r31.gba').read_bytes())
assert sha256(b).hexdigest()=='872b62ac353c3bc13acf6a751a77f57a6c534d0c179b69186723b7072e8471d9'
def patch(i,prev,new):
 assert struct.unpack_from('<I',b,i)[0]==prev
 struct.pack_into('<I',b,i,new)
patch(0x3f4b4,0xe0411000,0xe1a01001)
patch(0x40e80,0xe0420031,0xe3a00000)
patch(0x24348,0xe5801000,0xe1a00000)
patch(0x27b2c,0xe5850000,0xe1a00000)
Path('r32test.gba').write_bytes(b)
