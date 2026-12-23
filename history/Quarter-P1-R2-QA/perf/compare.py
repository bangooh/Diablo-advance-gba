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
 c.mem_write(0x8000000,path.read_bytes())
 return c
a,b=[emu(next(Path('.').glob(f'*{p}.gba'))) for p in ('P1','R2')]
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
for n in range(500):
 k=rng.randrange(1,259)
 d=rng.randrange(1,300) if n>10 else n+1
 dat=bytearray(rng.randbytes(1024));dat[24:28]=pack('<I',base+512)
 check(0x1a60c,0x1a63c,{0:k,1:base+512,2:d,7:base},bytes(dat),b'0',[0,1,7],('match',n))
for n in range(200):
 lens=[1,1]
 while len(lens)<min(286,n+2):
  j=rng.choice([i for i,k in enumerate(lens)if k<15])
  lens[j]+=1;lens.append(lens[j])
 rng.shuffle(lens)
 data=bytearray(rng.randbytes(4096))
 data[:len(lens)]=bytes(lens)
 check(0x1a67c,0x1a90c,{0:base+512+(n%2)*2,1:base,2:len(lens),14:0x8000010},bytes(data),bytes(128),[0,4,5,6,7,8,9,10,11,13,14],('huff',n))
for n,lens in enumerate(([0]*19,[1],[0,1],[1,0,0],[0]*30,[0,0,1,0],[1,1]+[0]*10,[0,1,1]+[0]*20)):
 data=bytearray(rng.randbytes(4096));data[:len(lens)]=bytes(lens)
 check(0x1a67c,0x1a90c,{0:base+512+(n%2)*2,1:base,2:len(lens),14:0x8000010},bytes(data),bytes(128),[0,4,5,6,7,8,9,10,11,13,14],("edge",n))
for n in range(1200):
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
print('PASS: 500 copies, 208 Huffman tables, 1200 blend rows')
