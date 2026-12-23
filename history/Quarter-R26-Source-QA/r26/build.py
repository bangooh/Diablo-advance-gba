from pathlib import Path
import subprocess,struct,hashlib
b=bytearray(Path('r25.gba').read_bytes())
assert hashlib.sha256(b).hexdigest()=='9e050e3503ef837ecfab8350117bf76af907fa8b4c3b2330835508bb078e2256'
def put(a,v):struct.pack_into('<I',b,a,v)
def jump(a,t,link=False):put(a,(0xeb000000 if link else 0xea000000)|(((t-a-8)//4)&0xffffff))
def asm(src,p,end,defs):
 def cmd(s):subprocess.check_call(('arm-none-eabi-'+s).split(),cwd='r26')
 cmd('as -mcpu=arm7tdmi '+src+'.s -o patch.o')
 cmd('ld -e 0x%x -Ttext=0x%x '%(0x8000000+p,0x8000000+p)+defs+' patch.o -o patch.elf')
 cmd('objcopy -O binary patch.elf patch.bin')
 data=Path('r26/patch.bin').read_bytes()
 assert p+len(data)<=end
 b[p:p+len(data)]=data
 print(src,hex(p+len(data)))
p=0x1ffba00
assert not any(b[p:p+512])
asm('gear',p,p+512,'--defsym=return_ok=0x803f84c --defsym=broken=0x803f874')
jump(0x3f844,p)
Path('r26.gba').write_bytes(b)
print(hashlib.sha256(b).hexdigest())
