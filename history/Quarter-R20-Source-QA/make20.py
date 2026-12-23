from pathlib import Path
from hashlib import sha256
import struct
from original import fetch
b=Path('qa/R18.gba').read_bytes()
assert sha256(b).hexdigest()=='fda9c3284e0eae033f267f4a79ca7f057f98959da487516801669d798dbf11bd'
p=0xab998
rgb=fetch('levels\\l3data\\l3.pal')
def dim(factors):
 return struct.pack('<12H',*(sum((int(rgb[i*3+k]*factor)//8)<<(5*k) for k in range(3)) for factor in factors for i in [2,10,18,26]))
base=[.60,.24,.085]
new=[(1+f)/2 for f in base]
assert dim(base)==b[p:p+24]
out=b[:p]+dim(new)+b[p+24:]
target=Path('r20/Diablo-Quarter-v0.8.1-P3-R20.gba')
target.write_bytes(out)
print('Brightness',base,new)
print('Changed bytes',sum(u!=v for u,v in zip(dim(base),dim(new))))
print(sha256(out).hexdigest())
