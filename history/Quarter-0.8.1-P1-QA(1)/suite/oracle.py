from unicorn import Uc,UC_ARCH_ARM,UC_MODE_ARM
from unicorn.arm_const import *
from random import Random
from pathlib import Path
r=Random(81)
cpu=Uc(UC_ARCH_ARM,UC_MODE_ARM)
cpu.mem_map(0x2000000,0x40000)
cpu.mem_map(0x8000000,0x2000000)
cpu.mem_write(0x8000000,next(Path('.').glob('*P1.gba')).read_bytes())
n=0
for w in range(1,256):
 for align in range(4):
  a=0x2000000+align
  h=32
  data=bytearray([255])*(w*h)
  out=bytearray()
  for y in range(h):
   l,k=sorted([r.randrange(w),r.randrange(w)])
   if y==0:l=k=w
   if y==1:l,k=0,w-1
   if y==2:l=k=w-1
   if y==3:l=k=0
   if l<w:
    data[y*w+l]=r.randrange(255);data[y*w+k]=r.randrange(255)
   out.extend((l,min(k+1,w)))
  cpu.mem_write(a,bytes(data))
  cpu.mem_write(0x2020000,b'Z'*68)
  for reg,v in [(UC_ARM_REG_R1,a),(UC_ARM_REG_R2,0x2020002),(UC_ARM_REG_R5,w),(UC_ARM_REG_R6,h)]:
   cpu.reg_write(reg,v)
  cpu.emu_start(0x8039820,0x80398ac,count=150000)
  assert cpu.reg_read(UC_ARM_REG_PC)==0x80398ac and cpu.mem_read(0x2020000,68)==b'ZZ'+out+b'ZZ' and cpu.mem_read(a,w*h)==data,(w,align)
  n+=h
print(n,'rows PASS')
