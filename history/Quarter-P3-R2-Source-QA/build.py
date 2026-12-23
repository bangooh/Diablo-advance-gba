import hashlib,subprocess,sys,struct
from pathlib import Path
b=bytearray(Path(sys.argv[1]).read_bytes())
if hashlib.sha256(b).hexdigest()!='19725edf083f15b2ca844e7902bb1a415eb23faac3e4589f639989ba8cb906d5':raise ValueError('Expected P3')
subprocess.run('arm-none-eabi-as -mcpu=arm7tdmi draw.s -o draw.o && arm-none-eabi-objcopy -O binary draw.o draw.bin',shell=True,check=True)
c=Path('draw.bin').read_bytes()
if not 0x6f5c<len(c)<=0x7004:raise ValueError('Invalid IWRAM patch')
off=0x1268
b[off+0x6f3c:off+len(c)]=c[0x6f3c:]
struct.pack_into('<II',b,0x5de60,0xe51ff004,0x03006f5c)
Path('Diablo-Quarter-v0.8.1-P3-R2.gba').write_bytes(b)
print(len(c)-0x6f3c,hashlib.sha256(b).hexdigest())
