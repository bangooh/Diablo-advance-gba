from pathlib import Path
import struct,hashlib,sys
data=bytearray(Path(sys.argv[1]).read_bytes())
if hashlib.sha256(data).hexdigest()!='a8a84c3c538575a8cf7b2efdc60e0ea46d446073051897ee32b1114d2fdf6abd':raise ValueError('Expected R33 Test')
# Ground only. Keep the existing shared projection and Q9 width, height, X and Y anchor calculations.
# Use the nominal ground-plane depth of 686 world units.
# numerator = 686 * 40 * 512 = 0xd66000. Denominator = depth * 40.
if struct.unpack_from('<II',data,0x50f80)!=(0xe3a00cc7,0xe380071e):raise ValueError('Scale instruction mismatch')
struct.pack_into('<II',data,0x50f80,0xe3a008d6,0xe3800a06)
with open(sys.argv[2],'xb') as out:out.write(data)
