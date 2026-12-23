from views import *
from hashlib import sha256
import subprocess
base=Path('r22')
b=bytearray(next(Path('r21').glob('*R21.gba')).read_bytes())
assert sha256(b).hexdigest()=='5846b1ff195a4745d418ef8152a8e09b6793397b83a3ab7ed04c49f770204683'
def cmd(s):return subprocess.check_output(('arm-none-eabi-'+s).split(),cwd=base)
cmd('as -mcpu=arm7tdmi angles.s -o a.o')
cmd('ld -Ttext=0x805f304 --defsym=sight=0x806eec4 -e select_frame --defsym=resume=0x805ea3c --defsym=poly=0x806efbc a.o -o a.elf')
cmd('objcopy -O binary a.elf a.bin')
sym={k:int(a,16)-0x8000000 for a,t,k in (r.split()for r in cmd('nm a.elf').decode().splitlines()if len(r.split())==3)}
p=0x5f304;code=(base/'a.bin').read_bytes()
assert p+len(code)<=0x5f488
b[p:p+64]=code[:64]
b[p+216:p+len(code)]=code[216:]
for a,k,op in [(0x5f2bc,"nearby",0xeb000000),(0x5ea38,'select_frame',0xea000000),(0x5ec60,'shade',0xeb000000)]:
 struct.pack_into('<I',b,a,op|(((sym[k]-a-8)//4)&0xffffff))
start=0x18b9f48
for i in range(8):
 j=round(i*15/7)
 b[start+i*2560:start+(i+1)*2560]=b[start+j*2560:start+(j+1)*2560]
pos=start+20480
for j,(pic,x,y) in enumerate(make()):
 h,w=pic.shape
 addr=0x18ca348 if j==0 else pos
 if j!=0:pos+=pic.size
 assert pos<=start+40960 and (j!=0 or addr+pic.size<=0x18cb094)
 struct.pack_into('<IHHhh',b,sym['table']+12*j,addr+0x8000000,w,h,x,y)
 b[addr:addr+pic.size]=pic.tobytes()
assert len(b)==33554432
(base/'Diablo-Quarter-v0.8.1-P3-R22.gba').write_bytes(b)
print(sha256(b).hexdigest())
