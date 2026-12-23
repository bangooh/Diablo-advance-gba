from unicorn import Uc,UC_ARCH_ARM,UC_MODE_ARM
from unicorn.arm_const import *
from pathlib import Path
import random,zlib,struct
def emu(rom):
 c=Uc(UC_ARCH_ARM,UC_MODE_ARM)
 for a,n in [(0x2000000,0x40000),(0x3000000,32768),(0x8000000,33554432)]:c.mem_map(a,n)
 c.mem_write(0x8000000,rom.read_bytes())
 c.mem_write(0x3000000,Path('mob8/iw').read_bytes())
 return c
x,y=emu(Path('base.gba')),emu(next(Path('.').glob('*P3.gba')))
def run(c,b,n):
 c.mem_write(0x2020000,b)
 c.mem_write(0x2000000,struct.pack('<I',n))
 c.mem_write(0x2000100,b'X'*(n+8))
 for r,k in [(UC_ARM_REG_SP,0x203e000),(UC_ARM_REG_LR,0x8000100),(UC_ARM_REG_R0,0x2000100),(UC_ARM_REG_R1,0x2000000),(UC_ARM_REG_R2,0x2020000),(UC_ARM_REG_R3,len(b))]:c.reg_write(r,k)
 c.emu_start(0x8019460,0x8000100,count=5000000)
 assert c.reg_read(UC_ARM_REG_PC)==0x8000100
 return c.reg_read(UC_ARM_REG_R0),c.mem_read(0x2000000,4),c.mem_read(0x2000100,n+8)
rng=random.Random(42)
for i in range(500):
 n=rng.randint(1,12000)
 data=rng.randbytes(rng.randint(1,n)) if i%2 else bytes(rng.randrange((i%31)+1) for j in range(n))
 data=(data*(1+n//len(data)))[:n]
 b=zlib.compress(data,1+i%9,wbits=-15)
 a=run(x,b,n);d=run(y,b,n)
 assert a==d,(i,a[:2],d[:2])
 assert a[0]==0 and d[2]==data+b'X'*8,(i,a[:2])
print('500 PASS')
