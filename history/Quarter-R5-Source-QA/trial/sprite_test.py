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
def run(c):
 c.mem_write(0x2000000,data)
 c.mem_write(0x2025f6c,pack('<I',0x200e000))
 c.mem_write(0x203af70,pack('<I',depth))
 c.mem_write(sp+16,pack('<II',palette,flag))
 for i,r in enumerate(regs):c.reg_write(r,init[i])
 c.emu_start(0x3005e0c,0x3005d04,count=6000)
 assert c.reg_read(UC_ARM_REG_PC)==0x3005d04
 return c.mem_read(0x2000000,len(data)),[c.reg_read(regs[i])for i in (2,5,6,7,8,9,10,11,13,14)]
for n in range(3000):
 if n%30==0:data=rng.randbytes(0x1a000)
 depth=rng.randrange(65536)
 flag=n%2
 palette=0x2019000 if not flag or n%6==1 else (n%6==3)*1
 w=rng.randint(1,240)
 init=[w,rng.randrange(65536),0x2018000,0,0,rng.randint(0,240-w),rng.randint(0,111),rng.randrange(0x1000,0x40000),0,0,0,0,0,sp,0]
 assert run(a)==run(b),n
print('3000 sprite rows passed')
