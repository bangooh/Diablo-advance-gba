from pathlib import Path
import subprocess,struct,hashlib
b=bytearray(Path('base.gba').read_bytes())
assert hashlib.sha256(b).hexdigest()=='b9b04cb3ecfcde21cadb805ef95f6711bea76087d69189b00775beb516cc273d'
def put(a,v):struct.pack_into('<I',b,a,v)
def jump(a,t,link=False):put(a,(0xeb000000 if link else 0xea000000)|(((t-a-8)//4)&0xffffff))
def asm(src,p,end,defs):
 def cmd(s):subprocess.check_call(('arm-none-eabi-'+s).split(),cwd='r24')
 cmd('as -mcpu=arm7tdmi '+src+'.s -o patch.o')
 cmd('ld -e 0x%x -Ttext=0x%x '%(0x8000000+p,0x8000000+p)+defs+' patch.o -o patch.elf')
 cmd('objcopy -O binary patch.elf patch.bin')
 data=Path('r24/patch.bin').read_bytes()
 assert p+len(data)<=end
 b[p:p+len(data)]=data
 print(src,hex(p+len(data)))
asm('wall',0x5f804,0x5f99c,'--defsym=next=0x8059eac')
jump(0x59ea8,0x5f804)
Path('r24.gba').write_bytes(b)
print(hashlib.sha256(b).hexdigest())
