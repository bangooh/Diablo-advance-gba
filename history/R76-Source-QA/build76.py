import struct,subprocess as sp,hashlib
from pathlib import Path as P
b=bytearray(P('QR75.gba').read_bytes())
assert hashlib.sha256(b).hexdigest()=='6568553d5e39c46bce0356822880cc5b7826175b0032cc67b33a7b5dd228d45f'
def put(a,v):struct.pack_into('<I',b,a,v)
def hook(a,name,op=0xea000000):put(a,op|((sym[name]-a-8)//4&0xffffff))
base=0x1a3cd20
sp.run(['arm-none-eabi-as','-mcpu=arm7tdmi','direct.s','-o','direct.o'],check=True)
sp.run('arm-none-eabi-ld -T direct.ld direct.o -o direct.elf'.split(),check=True)
sym={l.split()[2]:int(l.split()[0],16)-0x8000000 for l in sp.check_output('arm-none-eabi-nm direct.elf'.split()).decode().splitlines() if len(l.split())==3}
sp.run('arm-none-eabi-objcopy -O binary direct.elf direct.bin'.split(),check=True)
code=P('direct.bin').read_bytes();print(len(code));assert len(code)<6200 and not any(b[base:base+len(code)])
b[base:base+len(code)]=code
hook(0x20d3c,'route')
hook(0x20e7c,'finish')
hook(0x20eb8,'present')
hook(0x63cec,'empty',0xba000000)
hook(0x63be4,'mapcheck');hook(0x230c0,'checkmap');hook(0x20a90,'frame')
hook(0x63d54,'dispatch')
o=sym['blob']
b[o:o+768]=b[0x1a3c950:0x1a3cc50]
put(o+0xec,sym['earlydone']+0x8000000)
for at,d,x,y in [(0x63e38,4,8,11),(0x63f70,7,2,7),(0x63f9c,4,6,7)]:
 pos=o+256+at-0x63db8
 for i,op in enumerate([0xe0601200|(y<<16)|y,0xe0801201|(x<<16),0xe3100801,0x00c010b2,0xe1a00000]):put(pos+4*i,op)
b[0x45ef08:0x45ef0a]=b'76'
P('QR76.gba').write_bytes(b)
