from pathlib import Path
from hashlib import sha256
import subprocess,struct
b=bytearray(Path('base.gba').read_bytes())
assert sha256(b).hexdigest()=='8f855b1058dbef7eb8c8cd57097b7644627fd1e86389edfb5292c316022cd350'
p=0xa87f6
for i,s in enumerate([0,3,6,9,12,14]):b[p+i*1024:p+i*1024+1024]=b[p+s*1024:p+s*1024+1024]
def put(a,v):
 b[a:a+len(v)]=v
 return (a+len(v)+3)&~3
def bl(a,z):
 k=(z-a-4)//2
 put(a,struct.pack('<HH',0xf000|((k>>11)&2047),0xf800|(k&2047)))
def arm(a,z,link=True):
 put(a,struct.pack('<I',(0xeb000000 if link else 0xea000000)|(((z-a-8)//4)&0xffffff)))
pos=p+6144+2
defs=dict(omit=0x5a2f4,continuewall=0x59ffc,original=0x25264,old=0x6eeec,next=0x31d14,finish=0x31d24)
for n in ['compressed','decode','emission','colors','lookup','dim','remap']:
 defs[n]=pos;pos=put(pos,Path(n+'.bin').read_bytes())
copy=defs['copy']=pos
pos=put(pos,b[0x631f0:0x63434])
def run(s):subprocess.run(('arm-none-eabi-'+s).split(),check=True)
run('as -mcpu=arm7tdmi liquid.s -o liquid.o')
run('ld -e dispatch -Ttext='+hex(pos+0x8000000)+' '+' '.join('--defsym='+n+'='+hex(a+0x8000000)for n,a in defs.items())+' liquid.o -o liquid.elf')
run('objcopy -O binary liquid.elf liquid.bin')
end=put(pos,Path('liquid.bin').read_bytes())
print('headroom',p+16384-end)
assert end<=p+16384
symbols={s[2]:int(s[0],16)-0x8000000 for s in (x.split()for x in subprocess.check_output(['arm-none-eabi-nm','liquid.elf'],text=True).splitlines()) if len(s)==3}
arm(0x232d8,symbols['dispatch'])
arm(0x31d10,symbols['loadtiles'],False)
arm(0x59ff4,symbols['wall'],False)
arm(0x233b4,symbols['animate'])
def at(a):return copy+a-0x631f0
bl(at(0x63230),0x6f018)
bl(at(0x63324),symbols['cell'])
bl(at(0x633f6),symbols['texel'])
b[at(0x631f2)]=0x9a
b[at(0x63404)]=0x1a
assert len(b)==33554432
Path('qa/Diablo-Quarter-v0.8.1-P3-R19.gba').write_bytes(b)
print(sha256(b).hexdigest())
