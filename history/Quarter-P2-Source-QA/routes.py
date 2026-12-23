from unicorn import Uc, UC_ARCH_ARM, UC_MODE_ARM
from unicorn.arm_const import *
from pathlib import Path
from struct import pack,unpack
b=next(Path('.').glob('*P2.gba')).read_bytes()
u=Uc(UC_ARCH_ARM,UC_MODE_ARM)
for a,n in [(0x2000000,0x40000),(0x3000000,0x8000),(0x4000000,0x1000),(0x8000000,len(b))]:u.mem_map(a,n)
u.mem_write(0x8000000,b)
def reset():
 u.mem_write(0x4000208,b'\1\0')
 u.mem_write(0x3007118,pack('<I',5))
 u.mem_write(0x203ff28,bytes(24))
 u.reg_write(UC_ARM_REG_SP,0x3007e00)
 u.reg_write(UC_ARM_REG_LR,0x8000080)
def run(a,t):
 u.emu_start(a,t,count=5000)
 assert u.reg_read(UC_ARM_REG_PC)==t and u.reg_read(UC_ARM_REG_SP)==0x3007e00 and bytes(u.mem_read(0x4000208,2))==b'\1\0'
def slot(n=0):return unpack('<III',u.mem_read(0x203ff28+n*12,12))
for k in range(105):
 f=b[0xb6476+38*k]
 for j in range(3):
  reset()
  if j==0:
   u.reg_write(UC_ARM_REG_R6,0x2028a54);u.mem_write(0x2028a70,bytes([k]));run(0x8044570,0x803f3ec)
  else:
   u.reg_write(UC_ARM_REG_R6,k);u.reg_write(UC_ARM_REG_R0,2-j);u.reg_write(UC_ARM_REG_R2,3);run(0x8040e8c,0x8040e90)
   assert u.reg_read(UC_ARM_REG_R0)==(2-j)<<16
  assert slot()==(f*3+j,f*10+j*3,4 if j==2 else 3),(k,j,slot())
print('PASS 105 monster entries x 3 event hooks')
count=0
for i in range(1,37):
 p=0x7ceac+i*16
 if not any(b[p:p+4]):continue
 reset()
 u.reg_write(UC_ARM_REG_R5,i)
 u.mem_write(0x3007e04,pack('<9I',*([0]*8+[0x8000080])))
 u.reg_write(UC_ARM_REG_SP,0x3007dd8)
 u.mem_write(0x3007ddc,pack('<9I',*([0]*8+[0x8000080])))
 # The original epilogue discards one local and restores nine registers.
 u.reg_write(UC_ARM_REG_SP,0x3007dd8)
 run(0x8029fb8,0x8000080)
 assert slot(1)[0]in range(66,72) and slot(1)[2]==5
 count+=1
print('PASS',count,'spell table entries')
