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
a,b=emu(Path('base.gba')),emu(next(Path('.').glob('*P3-R5.gba')))
regs=[UC_ARM_REG_R0+j for j in range(13)]+[UC_ARM_REG_SP,UC_ARM_REG_LR]
sp=0x3007800
base=0x2010000
def run(c,pc,init,data):
 c.mem_write(base,data)
 c.mem_write(sp,pack('<II',init[4],init[5]))
 for i,r in enumerate(regs):c.reg_write(r,init[i] if i<4 else sp if i==13 else 0x8000100 if i==14 else 0x100+i)
 if pc==0x9a2d200:
  c.reg_write(regs[5],init[4]);c.reg_write(regs[6],init[5])
 c.emu_start(pc,0x8000100,count=400000)
 assert c.reg_read(UC_ARM_REG_PC)==0x8000100
 return c.mem_read(base,len(data)),[c.reg_read(regs[i])for i in ([0,13] if pc==0x9a2d200 else [0,*range(4,12),13])]
for i in range(2500):
 d=rng.randbytes(4096)
 j=base+1536+i%4
 init=[base+4+i%4,rng.randrange(1000),base+1200,64 if i%5 else rng.randrange(120),j,j+(rng.randrange(16) if i%9==0 else 2048)]
 pc=0x3000ec8
 u,v=[run(c,pc,init,d)for c in [a,b]]
 assert u==v,(i,u[1],v[1])
print('2500 decode comparisons passed')
for i in range(1200):
 w,h=rng.randint(1,200),rng.randint(1,48)
 d=bytearray(b'\xff'*(w*h+200))
 for _ in range(i%110):d[rng.randrange(w*h)]=rng.randrange(255)
 init=[0,base+i%4,base+w*h+8,0,w,h]
 assert run(a,0x9a2d200,init,bytes(d))==run(b,0x9a2d200,init,bytes(d))
print('1200 span comparisons passed')
