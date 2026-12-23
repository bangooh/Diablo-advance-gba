import subprocess,struct,zlib,sys
from pathlib import Path
b=Path(sys.argv[1]).read_bytes()
pos=b.index(b'gbAs')
raw=zlib.decompress(b[pos+4:])
assert struct.unpack_from('<I',raw,8)[0]==zlib.crc32(Path('QR71Font.gba').read_bytes())
Path('raw').write_bytes(raw)
