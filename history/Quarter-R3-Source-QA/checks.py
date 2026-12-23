from struct import unpack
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
a,b=emu(Path('base.gba')),emu(next(Path('.').glob('*P3-R3.gba')))
regs=[UC_ARM_REG_R0+j for j in range(13)]+[UC_ARM_REG_SP,UC_ARM_REG_LR]
sp=0x3007800
base=0x2010000
# Stop at either original branch destination.
from unicorn import UC_HOOK_CODE
for c in (a,b):
 for pc in (0x80468c0,0x8046a00):c.hook_add(UC_HOOK_CODE,lambda u,*_:u.emu_stop(),begin=pc,end=pc)
p=0x2028a54
def act(c):
 c.mem_write(p,bytes(dat))
 c.mem_write(sp,pack('<11I',idx,0,0,0,p+40*idx,0,0,0,0,y,x))
 c.reg_write(regs[13],sp)
 c.emu_start(0x8046984,0x8000100,count=6000)
 return c.reg_read(UC_ARM_REG_PC)
for i in range(1600):
 idx=rng.randrange(80)
 x,y=rng.randrange(20000),rng.randrange(20000)
 dat=bytearray(3200)
 for j in range(80):
  q=j*40
  for off in [0,16]:
   dat[q+off:q+off+8]=pack('<ii',x+rng.randrange(-900,901),y+rng.randrange(-900,901))
  dat[q+24:q+26]=pack('<h',rng.randrange(-2,6))
  dat[q+29]=rng.randrange(3)
 u,v=act(a),act(b)
 assert u==v and u in (0x80468c0,0x8046a00),(i,hex(u),hex(v))
print('1600 collision comparisons passed',flush=True)
def sound(c,k,j,u,v):
 c.mem_write(0x203fec0,pack('<4I',k,j,0,5))
 c.mem_write(0x203fedc,pack('<ii',u,v))
 c.reg_write(regs[0],base)
 c.reg_write(regs[13],sp)
 c.reg_write(regs[14],0x8000100)
 c.emu_start(0x9a2b7cc,0x8000100,count=20000)
 assert c.reg_read(UC_ARM_REG_PC)==0x8000100
 return c.mem_read(base,256),c.mem_read(0x203fec0,36)
for k in range(6):
 n=unpack('<I',a.mem_read(0x9a2bf70+8*k,4))[0]
 print(k,n,flush=True)
 for j in [0,1,n-1]+[rng.randrange(n) for i in range(500)]:
  u,v=rng.randint(-8128,8127),rng.randint(-8128,8127)
  assert sound(a,k,j,u,v)==sound(b,k,j,u,v),(k,j)
print('3018 audio blocks passed')
