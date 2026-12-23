from pathlib import Path
from hashlib import sha256
import struct
b=bytearray(Path('r27.gba').read_bytes())
assert sha256(b).hexdigest()=='82cab3fedef4e12ccdc343f14ab2f6b05bb6058b765e1afd0933b29f481193e1'
# Player depth 686 at the current camera. Continue the seven opacity probes up to this depth.
assert struct.unpack_from('<II',b,0x5fbf0)==(0xe3a00089,0xe3800c02)
struct.pack_into('<I',b,0x5fbf0,0xe3a000ae)
Path('r28.gba').write_bytes(b)
print(sha256(b).hexdigest())
