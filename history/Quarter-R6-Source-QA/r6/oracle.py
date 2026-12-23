from pathlib import Path
from unicorn import Uc,UC_ARCH_ARM,UC_MODE_ARM
from unicorn.arm_const import *
from random import Random
from struct import pack
rng=Random(812)
def emu(path):
 c=Uc(UC_ARCH_ARM,UC_MODE_ARM)
 c.mem_map(0x2000000,0x40000)
 c.mem_map(0x3000000,0x8000)
 c.mem_map(0x8000000,0x2000000)
 c.mem_write(0x8000000,path.read_bytes()); c.mem_write(0x3000000,path.read_bytes()[0x1268:0x1268+0x7100])
 return c
a,b=emu(Path('base.gba')),emu(next(Path('.').glob('*P3-R6.gba')))
regs=[UC_ARM_REG_R0+j for j in range(13)]+[UC_ARM_REG_SP,UC_ARM_REG_LR]
sp=0x3007800
from struct import unpack,unpack_from
c=b
def read(addr):return unpack('<I',c.mem_read(addr,4))[0]
def call(src,plen,size):
 c.mem_write(sp,b'\0'*8)
 for r,v in zip(regs[:4]+regs[-2:],[src,0x8000+plen,size,0,sp,0x8000100]):c.reg_write(r,v)
 c.emu_start(0x8038cc4,0x8000100,count=1600000)
 assert c.reg_read(UC_ARM_REG_PC)==0x8000100
 return c.reg_read(regs[0])
def check():
 bound=read(0x2033af8)>>16
 assert bound<64
 meta=c.mem_read(0x20336f0,1024)
 active=[]
 for i in range(64):
  src,off,size,_,_,_,allocation=unpack_from('<I6H',meta,i*16)
  if not src:continue
  assert i>=bound and allocation>=size and (off+allocation<=38400 or 38400<=off and off+allocation<=46592)
  active.append((off,off+allocation,i))
 active.sort()
 assert all(x[1]<=y[0]for x,y in zip(active,active[1:]))
 if read(0x2033af0)&255:
  keys=[i for _,_,i in active if c.mem_read(0x20377cc+i,1)[0]]
  assert len(keys)==read(0x2037780) and list(c.mem_read(0x2037784,len(keys)))==keys
def reset():
 c.mem_write(0x20336f0,bytes(1036));c.mem_write(0x2037780,bytes(140))
for frame in range(180):
 if frame%30==0:reset()
 c.mem_write(0x2033af0,bytes([int(frame%4!=0)]))
 c.mem_write(0x2037780,bytes(140))
 for j in range(18):
  k=rng.randrange(24) if frame%10 else rng.randrange(100,220)
  if frame%30 in [0,1,2,3]:k=100+frame%30*18+j
  w,h=((5,3) if k>=100 else [(64,62),(128,62),(34,33),(72,70),(70,117),(76,118),(45,57),(25,29)][k%8])
  if frame%30==8 and j==1:k,w,h=240,240,158
  src=0x9000000+0x4000*k
  n=w*h;size=n+(n&1)+2*h
  payload=pack('<BHBBBB',33,size,w,h,1,k)+bytes((n+3)//4+4)
  c.mem_write(src,payload)
  ptr=call(src,len(payload),size)
  expect=bytes([k])*n+bytes(n&1)+bytes([0,w])*h
  assert bytes(c.mem_read(ptr,size))==expect,(frame,j,k,hex(ptr))
  check()
print('3240 cache calls passed',read(0x2037774),read(0x2037778),read(0x20377c8))
