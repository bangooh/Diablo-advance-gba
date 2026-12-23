from pathlib import Path
import struct,hashlib,sys
v=bytearray(Path(sys.argv[1]).read_bytes())
if hashlib.sha256(v).hexdigest()!='f673b8069bfc98222293467c11f817f94518ecf6a90de3b01e32fea1634749d9':raise ValueError("Expected 0.8.1 R34 Test")
d=Path(__file__).with_name("changes.bin").read_bytes()
for pos,chunk in struct.iter_unpack("<I128s",d):v[pos:pos+128]=chunk
if hashlib.sha256(v).hexdigest()!='89d8a413ea8b467ff2e5514034e51e74f2eef81192ea11f1be9df67ce7a2a00f':raise ValueError("R35 verification failed")
with open(sys.argv[2],"xb") as f:f.write(v)
