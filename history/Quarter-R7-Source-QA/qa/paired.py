import struct
from pathlib import Path
d=bytearray(Path('/dev/shm/r36/seed0/s1').read_bytes())
for i in (0x260,0x4bc,0x20f20,0x20f38,0x20f5c,0x20f68):
 v=struct.unpack_from('<I',d,i)[0]
 assert 0x6017000<=v<0x6017400
 struct.pack_into('<I',d,i,v-0x6017000+0x203950c)
d[0x21000+0x3950c:0x21000+0x3980c]=d[0x9000+0x10000-0x1000:0x18300]
Path('paired').write_bytes(d)
