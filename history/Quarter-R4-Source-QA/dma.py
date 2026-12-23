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
from unicorn import UC_HOOK_MEM_WRITE
for c in (a,b):c.mem_map(0x4000000,4096)
def run(c,n,start,end):
 writes=[]
 hook=c.hook_add(UC_HOOK_MEM_WRITE,lambda c,access,addr,size,val,user:writes.append((addr,val)))
 for r,v in zip(regs,[0,n,0x2000000,0,0,sp+212,0x40000d4,0,0,12,0,0,0,sp,0]):c.reg_write(r,v)
 c.emu_start(0x8000000+start,0x8000000+end,count=1500)
 assert c.reg_read(UC_ARM_REG_PC)==0x8000000+end
 c.hook_del(hook)
 return writes,[c.reg_read(r)for r in regs]
for x in [(6720,0x20d3c,0x20d74),(13440,0x20d88,0x20dbc)]:
 assert run(a,*x)==run(b,*x)
 print(x[0],'OK')
