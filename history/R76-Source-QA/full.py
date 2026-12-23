from mac import *
import struct
pc=u.from_address(p.from_address(core.value).value+60)
def until(addr):
 for _ in range(2000000):
  if pc.value==addr+4:return
  step()
 raise Exception(hex(pc.value))
def word(e,i):return struct.unpack_from('<I',e,i)[0]
out=open(sys.argv[1][:4]+'.match','w')
for k in [64,16,32,128,0]:
 for n in [10,40,70,100,130,160,190,220,250,280,310,340,370,400,450]:
  f=Path(f'point{k}-{n}')
  if sys.argv[1]=='QR75.gba':
   reset(Path('raw').read_bytes());key(k)
   for _ in range(n):frame()
   until(0x8020bbc);f.write_bytes(state())
  reset(f.read_bytes());key(k);until(0x80209d8)
  a=state()[0x21000:]
  off=word(a,0x25f6c)-0x2000000
  assert 0<=off<=0x40000-38400
  data=a[off:off+38400]+a[16:0xd210]+a[0x3c3d4:0x3d3d4]+a[0x3d54c:0x3f908]
  g=Path('out'+str(k)+'-'+str(n))
  if sys.argv[1]=='QR75.gba':g.write_bytes(data)
  print(k,n,a[0x24f58],sum(x!=y for x,y in zip(data,g.read_bytes())),file=out,flush=True)
