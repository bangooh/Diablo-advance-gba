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
a,b=emu(Path('base.gba')),emu(next(Path('.').glob('*P3-R2.gba')))
regs=[UC_ARM_REG_R0+j for j in range(13)]+[UC_ARM_REG_SP,UC_ARM_REG_LR]
sp=0x3007800
base=0x2010000
def check(st,en,values,buf,stack,watch,tag):
 def run(c):
  c.mem_write(base,buf)
  c.mem_write(sp,stack)
  for i in range(15):c.reg_write(regs[i],values.get(i,sp if i==13 else 0))
  c.emu_start(0x8000000+st,0x8000000+en,count=200000)
  assert c.reg_read(UC_ARM_REG_PC)==0x8000000+en,tag
  return [c.reg_read(regs[j]) for j in watch],c.mem_read(base,len(buf))
 x,y=run(a),run(b)
 assert x==y,(tag,x[0],y[0],next((j for j,(s,t)in enumerate(zip(x[1],y[1])) if s!=t),None))
for n in range(3000):
 width=rng.randrange(2,241)
 ip=rng.randrange(width-1)
 step=rng.randrange(1,200000)
 start=ip*step
 dat=bytearray(rng.randbytes(8192))
 dat[3072:3328]=bytes(rng.choice([0,0,0,1,2,3,4,5])for i in range(256))
 st=[0]*20
 st[13]=rng.randrange(65536);st[14]=base;st[16]=step*2;st[17]=base+3072;st[18]=width
 reg={0:base+ip*2,1:start,2:width,3:ip,4:base+1024,9:step,10:0,11:base+4096,12:ip,14:n%2}
 check(0x5de54,0x5df1c,reg,bytes(dat),pack('<20I',*st),[1,3,4,5,9,10,11,13,14],('blend',n))
def div(c,u,v):
 for i,z in [(0,u),(1,v),(2,base),(13,sp),(14,0x8000100)]:c.reg_write(regs[i],z)
 c.mem_write(base,b'XXXX')
 c.emu_start(0x3006f3c,0x8000100,count=2000)
 assert c.reg_read(UC_ARM_REG_PC)==0x8000100 and c.reg_read(UC_ARM_REG_SP)==sp
 return c.reg_read(regs[0]),int.from_bytes(c.mem_read(base,4),'little')
cases=[0,1,2,3,7,128,65535,65536,0x7fffffff,0x80000000,0xffffffff]
pairs=[(i,j) for i in cases for j in cases]+[(rng.getrandbits(32),rng.getrandbits(1+n%32)) for n in range(10000)]
for u,v in pairs:
 x=div(a,u,v);y=div(b,u,v)
 assert x==y,(u,v,x,y)
print('PASS 3000 blend rows and',len(pairs),'division pairs')
