from pathlib import Path
import subprocess as sp,struct,hashlib
b=bytearray(Path('QR56Info.gba').read_bytes())
assert hashlib.sha256(b).hexdigest()=='ca55160fc0358c539c2d609cdf95672d7014228bc4194d0573779eb468158de1'
def put(i,v):struct.pack_into('<I',b,i,v)
def run(s):return sp.check_output(('arm-none-eabi-'+s).split()).decode()
names=' '.join('-DNAME%d=%s'%(i,hex(p)) for i,p in enumerate(struct.unpack_from('<5I',b,0x284330)))
run('gcc -mcpu=arm7tdmi -marm -Os -ffreestanding -fno-builtin -nostdlib -Wl,-Ttext=0x0845b800,-e,direct r57/input.s r57/potion.c -o r57.elf '+names)
run('objcopy -O binary -j .text -j .rodata r57.elf r57.bin')
sy={s[2]:int(s[0],16) for l in run('nm r57.elf').splitlines() if len(s:=l.split())==3}
code=Path('r57.bin').read_bytes()
assert len(code)<=2048
b[0x45b800:0x45b800+len(code)]=code
for i,n in [(0x29e4c,'step'),(0x27014,'keys'),(0x2659c,'draw'),(0x2cb48,'restore'),(0x2b0b8,'hero'),(0x2c0bc,'hero'),(0x26dd0,'direct'),(0x26e94,'via_menu'),(0x2b334,'cancel')]:
 op={'draw':0xea,'direct':0x0a}.get(n,0xeb)
 put(i,(op<<24)|((sy[n]-0x8000008-i)//4))
put(0x66804,sy['names'])
b[0x666d8]=6
b[0x6fc68c]=0x33
assert b[0x45b764]==0x23
b[0x45b764]=0x33
put(0x241d0,0xea000023)
b[0x241d4:0x2425c]=bytes(0x88)
put(0x240c0,0xe310000c)
put(0x26d9c,0xe310000c)
put(0x2b2c0,0xe3100006)
put(0x6664c,sy['help'])
b[0x77668:0x77676]=b'SELECT: QUICK\0'
for y in range(116,121):
 a=0x85948+y*240
 b[a+209:a+237]=bytes([208])*3+b[a+213:a+236]+bytes([208])*2
b[0x45ef08:0x45ef0a]=b'57'
Path('QR57Info.gba').write_bytes(b)
print(len(code),len(b),hashlib.sha256(b).hexdigest())
