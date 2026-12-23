from pathlib import Path
import subprocess,struct,hashlib
b=bytearray(Path('r26.gba').read_bytes())
assert hashlib.sha256(b).hexdigest()=='51e6e290eff4d9ff4a07d2db9c32e9c345b61864bacbd3ee2cd4273138699092'
def put(a,v):struct.pack_into('<I',b,a,v)
def jump(a,t,link=False):put(a,(0xeb000000 if link else 0xea000000)|(((t-a-8)//4)&0xffffff))
def asm(src,p,end,defs):
 def cmd(s):subprocess.check_call(('arm-none-eabi-'+s).split(),cwd='p27')
 cmd('as -mcpu=arm7tdmi '+src+'.s -o patch.o')
 cmd('ld -e 0x%x -Ttext=0x%x '%(0x8000000+p,0x8000000+p)+defs+' patch.o -o patch.elf')
 cmd('objcopy -O binary patch.elf patch.bin')
 data=Path('p27/patch.bin').read_bytes()
 assert p+len(data)<=end
 b[p:p+len(data)]=data
 print(src,hex(p+len(data)))
p=0x1ffbc00
assert not any(b[p:p+512])
asm('drop',p,p+512,'--defsym=normal=0x80416c4 --defsym=place=0x8041700 --defsym=common=0x8042624 --defsym=quality=0x801d118 --defsym=validate=0x8042648')
jump(0x416c0,p)
jump(0x42620,p+48)
Path('r27.gba').write_bytes(b)
print(hashlib.sha256(b).hexdigest())
