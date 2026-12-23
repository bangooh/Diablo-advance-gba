from pathlib import Path
import sys,struct,hashlib
base=Path(sys.argv[1] if len(sys.argv)>1 else 'r43/Quarter-R43-StableView.gba').read_bytes()
assert hashlib.sha256(base).hexdigest()=='0322c5352579c247cfbbdefc49505733cfa5e649e84079c625c90a56ef4ed7cf'
b=bytearray(base)
def first(t):return struct.unpack_from('<H',b,746628+t*38)[0]
ramp={25:24,47:40,59:52,77:64,82:80,109:105,114:113,142:134,1:145,154:155}
families={first(14):26,first(26):24,first(30):25,first(54):25}
types=[t for t in range(253) if first(t) in families]
for t in types:
 a=0x104ab4+t*256
 for i in range(16,families[first(t)]):
  b[a+i]=ramp.get(b[a+i],b[a+i])
print(types,hashlib.sha256(b).hexdigest())
Path(__file__).with_name('Quarter-R44-Skeleton.gba').write_bytes(b)
