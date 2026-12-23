from pathlib import Path
import sys,subprocess,struct,hashlib
b=bytearray(Path(sys.argv[1]).read_bytes())
if hashlib.sha256(b).hexdigest()!='9b6c29dadca294a93f2ccf015cf9ed05af857f55df05904770600fbed04d7925':raise ValueError('Expected Quarter P3 R2')
subprocess.run('arm-none-eabi-as -mcpu=arm7tdmi decode.s -o decode.o && arm-none-eabi-objcopy -O binary decode.o decode.bin',shell=True,check=True)
c=Path('decode.bin').read_bytes()
row=next(int(l.split()[0],16) for l in subprocess.check_output(['arm-none-eabi-nm','decode.o'],text=True).splitlines() if l.endswith(' row'))
print(hex(row),hex(len(c)))
if len(c)>0x10d8:raise ValueError('IWRAM overflow')
b[0x1268+0xec8:0x1268+len(c)]=c[0xec8:]
struct.pack_into('<II',b,0x1a2d200,0xe51ff004,0x3000000+row)
for name,addr,start,end in [('audio',0x1a2b884,0,0xb0),('actors',0x468c0,0xc4,0x140)]:
 subprocess.run(['arm-none-eabi-as','-mcpu=arm7tdmi',name+'.s','-o',name+'.o'],check=True)
 subprocess.run(['arm-none-eabi-objcopy','-O','binary',name+'.o',name+'.bin'],check=True)
 data=Path(name+'.bin').read_bytes()
 assert len(data)>=end
 b[addr+start:addr+end]=data[start:end]
Path('Diablo-Quarter-v0.8.1-P3-R3.gba').write_bytes(b)
print(hashlib.sha256(b).hexdigest())
