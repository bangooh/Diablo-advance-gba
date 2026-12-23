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
a,b=emu(Path('base.gba')),emu(next(Path('.').glob('*P3-R4.gba')))
regs=[UC_ARM_REG_R0+j for j in range(13)]+[UC_ARM_REG_SP,UC_ARM_REG_LR]
sp=0x3007800
def run(c):
 c.mem_write(0x2000000,data)
 c.mem_write(sp,pack('<5I',*args))
 c.mem_write(0x3007110,pack('<I',pal))
 for r,v in zip(regs,[0x2000000,0x2010000,0x2020000,uv]+[0]*9+[sp,0x3007900]):c.reg_write(r,v)
 c.emu_start(0x3000000+pc,0x3007900,count=10000)
 assert c.reg_read(UC_ARM_REG_PC)==0x3007900
 return c.mem_read(0x2000000,0x20000),[c.reg_read(r) for r in regs if r==regs[0] or r in regs[4:12]]
for pc in (0x328,0x694c,0x6a08):
 for i in range(2000):
  if i%20==0:data=rng.randbytes(0x22000)
  pal=0x2021000 if (i//8)%2 else 0
  uv=rng.getrandbits(32)
  args=[rng.getrandbits(32) for _ in range(3)]+[rng.randint(1,120),0]
  if pc==0x328:
   uv=rng.randrange(-655360,6000000)&0xffffffff
   args=[rng.randrange(-160000,160000)&0xffffffff,rng.randrange(65536),rng.randint(1,64),240,i%8]
  assert run(a)==run(b),(pc,i,args,uv,pal)
 print(hex(pc),'OK',flush=True)
