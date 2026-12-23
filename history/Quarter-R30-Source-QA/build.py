from pathlib import Path
import hashlib,struct
b=bytearray(Path('r29.gba').read_bytes())
assert hashlib.sha256(b).hexdigest()=='4a523c41834c9c1f500e7f87da23b91c10d2cfafae0507ac14c788e9edb7a070'
def patch(i,w):struct.pack_into('<I',b,i,w)
# Last complete 38-byte monster record is 248. Retain bank guard.
patch(0x1a2c82c,0xe35000f8)
# Sound group 22 has no bank. Same five animation descriptors as 50-53.
entry=lambda i:0xb6476+38*i
assert [i for i in range(249) if b[entry(i)]>21]==[133,144,151]
for i in (133,144,151):assert b[entry(i)+14:entry(i)+38]==b[entry(50)+14:entry(50)+38]
assert b[entry(50)]==9
patch(0x1a2c860,0x83a03009)
import os,sys
sys.path.insert(0,str(Path('gfx').resolve()))
os.chdir('gfx');sys.argv=['build','../r29.gba']
import cleanup,strict
cleanup.mask=strict.strict
cleanup.clean(b)
import numpy as np
seen=set();num=0
for left,right in zip(cleanup.frames(cleanup.d),cleanup.frames(bytes(b)),strict=True):
 p,q=left[-1],right[-1]
 if np.array_equal(p,q):continue
 assert np.all((q==p)|((q==255)&strict.strict(p)))
 if left[2] not in seen:num+=int((p!=q).sum());seen.add(left[2])
print('verified',len(seen),num)
from attack import apply
apply(b)
Path('../r30.gba').write_bytes(b)
