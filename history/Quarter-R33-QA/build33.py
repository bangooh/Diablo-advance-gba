from pathlib import Path
import struct,sys,hashlib
b=bytearray(Path(sys.argv[1]).read_bytes())
code=Path(__file__).with_name("fix.bin").read_bytes()
base=0x1ffbb20
if hashlib.sha256(b).hexdigest()!='888ea685e78c3a4bf7ff12a957d0980195e192f28136c7ed1e992fa378caae7e':
 raise ValueError('Expected Quarter 0.8.1 R32 Test')
for start,end in [(0,224),(0x618,len(code))]:
 assert not any(b[base+start:base+end])
 b[base+start:base+end]=code[start:end]
for a,old,offset,op in [(0x24adc,0xeb0010e3,0,0xeb000000),(0x3f628,0xe92d4010,48,0xea000000),(0x28240,0xe59f00ac,80,0xea000000)]:
 assert struct.unpack_from('<I',b,a)[0]==old
 struct.pack_into('<I',b,a,op|((base+offset-a-8)//4))
if hashlib.sha256(b).hexdigest()!="a8a84c3c538575a8cf7b2efdc60e0ea46d446073051897ee32b1114d2fdf6abd": raise ValueError("Unexpected output")
Path(sys.argv[2]).write_bytes(b)
