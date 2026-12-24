from pathlib import Path
import struct,sys,hashlib
rom=bytearray(Path(sys.argv[1]).read_bytes())
if hashlib.sha256(rom).hexdigest()!='65347d120be84e72ee9cf1173ba91678b5db8ee1a090a7dc5051feb07b5ef1e6':
    sys.exit('Expected the R80 release')
# Verify all direct sprite rows before narrowing the half-rate renderer range.
ranges=[[],[]]
for i in range(17192):
    o,w,h=struct.unpack_from('<IHH',rom,0xb89e4+16*i)
    n=struct.unpack_from('<H',rom,0xfbc64+2*i)[0]
    for j in range(1 if n else (h+31)//32):
        a,l=(o,n) if n else struct.unpack_from('<IH',rom,0x71ba78+o+8*j)
        start=0x71ba78+a
        if l&32768 and rom[start]==32:
            ranges[i>=16584].append((start,start+(l&32767)))
limit=min(a for a,b in ranges[1])
if limit!=0x1356dc8 or max(b for a,b in ranges[0])>limit:
    sys.exit('Direct sprite ranges are not disjoint')
struct.pack_into('<I',rom,0x7ff0,0x8000000+limit)
rom[0x45ef08:0x45ef0a]=b'81'
with open(sys.argv[2],'xb') as f:f.write(rom)
print(hashlib.sha256(rom).hexdigest())
