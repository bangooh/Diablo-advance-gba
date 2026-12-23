from fresh import *
import json
rev=Path(rom).parent
def block(base,size):
 return b''.join(struct.pack('<I',BusRead32(base+i)&0xffffffff) for i in range(0,size,4))
def digest(data):return hashlib.sha256(data).hexdigest()
for n in range(1,17):
 seed=123457 if n==5 else 0
 LoadState(ct.create_string_buffer((rev/f's{seed}-{n}.bin').read_bytes()))
 for i in range(80):wr(0x28a6c+40*i,0)
 wr(0x375c0,0);wr(0x3a0c0,0)
 x,z=json.load(open(f'r47/{seed}/{n:02}-walk.json'))['start']
 for yaw in [0,32,67,128,192,255]:
  for d in (0,13):
   place(x+d,z-d);wr(0x28a4c,yaw);wr(0x28a50,yaw);press(45)
   b=rd(0x3c350)
   assert b in (0,1) and (iq(8),iq(4),iq(0))==(x+d,z-d,yaw),(pos(),iq(8),iq(4),iq(0))
   print(n,yaw,d,digest(block(0x202664c+2560*b,1792)),digest(block(0x202ba3c,26880)),digest(bytes(pic)[:240*112*4]))
