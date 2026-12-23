from pathlib import Path as P
import struct,subprocess
b=bytearray(P('QR53Info.gba').read_bytes())
at=0x6fc280
code=P('t.bin').read_bytes();b[at:at+len(code)]=code
struct.pack_into('<I',b,0x403b4,0xea000000|((at-0x403bc)//4))
P('death.gba').write_bytes(b)
for h in (1,20000):
 s=f'./sim death.gba -prop w2028a4c=60 b20375c0=0 b20376f4=1 20 w2028a54=980 w2028a58=2f34 w2028a5c=980 w2028a60=2f34 w2028a64=980 w2028a68=2f34 w2028a6c={h:x} w2028a6e={h:x} b2028a70=1e w2028a74=80 w30072d4=e 5 w2028a5c=1e w2028a60=80 70'
 subprocess.run(s.split(),check=True,capture_output=True)
 print(h,struct.unpack_from('<h',P('ew').read_bytes(),0x28a6c),struct.unpack_from('<I',P('iw').read_bytes(),0x72d4),P('ew').read_bytes()[0x39fb0:0x39fc0].hex())
