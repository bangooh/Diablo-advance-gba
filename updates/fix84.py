from pathlib import Path
import struct,hashlib
p=Path("game.gba")
d=bytearray(p.read_bytes())
if hashlib.sha256(d).hexdigest()=="4b4c37aad9f9b4d3bb665c72eba119d10002677d65050403e122ac62028971aa":
 # Match the historical linker's Thumb then ARM veneer order.
 for a in range(0x1a2a614,0x1a2ae8c,2):
  x,y=struct.unpack_from("<HH",d,a)
  if x==0xf000 and y==0xf800+(0x1a2afbc-a-4)//2:struct.pack_into("<H",d,a+2,y-6)
 a=0x1a2afb0
 d[a:a+20]=d[a+12:a+20]+d[a:a+12]
 d[a+4]+=3
 d[0x1a2af84]+=2
 p.write_bytes(d)
