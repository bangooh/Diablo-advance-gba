from pathlib import Path
from hashlib import sha256
import sys
source=Path(sys.argv[1]) if len(sys.argv)>1 else Path('r42/Quarter-R42-Performance-Test.gba')
b=bytearray(source.read_bytes())
assert sha256(b).hexdigest()=='47524ec7c142d5d9865811ac2441c2554c81fcfb5314096503052c00a2dac124'
# Restore R41 camera coordinate tests and original cached image transfer.
b[0x20bfc:0x20c04]=bytes.fromhex('100f9fe5001090e5')
b[0x20ec8:0x20ecc]=bytes.fromhex('9c099fe5')
print(sha256(b).hexdigest())
Path(__file__).with_name('Quarter-R43-StableView.gba').write_bytes(b)
