from pathlib import Path
import subprocess,struct,hashlib
b=bytearray(Path('r24.gba').read_bytes())
assert hashlib.sha256(b).hexdigest()=='488dd3dbfeffc2db7c7af56fb0390a0ea9b56618495f2e0de119e615f5842504'
def put(a,v):struct.pack_into('<I',b,a,v)
def jump(a,t,link=False):put(a,(0xeb000000 if link else 0xea000000)|(((t-a-8)//4)&0xffffff))
def asm(src,p,end,defs):
 def cmd(s):subprocess.check_call(('arm-none-eabi-'+s).split(),cwd='r25')
 cmd('as -mcpu=arm7tdmi '+src+'.s -o patch.o')
 cmd('ld -e 0x%x -Ttext=0x%x '%(0x8000000+p,0x8000000+p)+defs+' patch.o -o patch.elf')
 cmd('objcopy -O binary patch.elf patch.bin')
 data=Path('r25/patch.bin').read_bytes()
 assert p+len(data)<=end
 b[p:p+len(data)]=data
 print(src,hex(p+len(data)))
asm('trim',0x44a34,0x44b04,'')
asm('tick',0x5f8c4,0x5f99c,'--defsym=skip=0x8040218 --defsym=animate=0x8040268 --defsym=resume=0x8043484')
jump(0x43480,0x5f8c4)
jump(0x40264,0x5f8c4+16)
Path('r25.gba').write_bytes(b)
print(hashlib.sha256(b).hexdigest())
