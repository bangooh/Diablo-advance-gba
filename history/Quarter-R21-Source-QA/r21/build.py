from assets import *
import subprocess,hashlib
b=bytearray(Path('qa/R18.gba').read_bytes())
assert hashlib.sha256(b).hexdigest()=='fda9c3284e0eae033f267f4a79ca7f057f98959da487516801669d798dbf11bd'
dest=Path('r21')
def cmd(s):return subprocess.check_output(('arm-none-eabi-'+s).split(),cwd=dest)
cmd('as -mcpu=arm7tdmi stairs.s -o code.o')
symbols=dict(ground=0x5f360,sight=0x6eec4,project=0x6eecc,finish=0x5fad4,scaled=0x5fab0,polygon=0x6efbc,occluded=0x58cc4,panel=0x5ebf0,cuboid=0x5f0b8,sprite=0x5fa24,ascent=0x5e408)
cmd('ld -Ttext=0x805e9f4 -e down -o code.elf code.o '+' '.join('--defsym='+k+'='+hex(v+0x8000000) for k,v in symbols.items()))
cmd('objcopy -O binary code.elf code.bin')
sym={k:int(a,16)-0x8000000 for a,t,k in (r.split()for r in cmd('nm code.elf').decode().splitlines()if len(r.split())==3)}
code=(dest/'code.bin').read_bytes()
print(len(code))
assert len(code)<=0x96c
b[0x5e9f4:0x5ebf0]=code[:508]
b[0x5f274:0x5f274+len(code)-0x880]=code[0x880:]
b[0x5f360:0x5f3dc]=b[0x5f03c:0x5f0b8]
struct.pack_into('<I',b,0x5f3cc,0xeb000000|((0x6efbc-0x5f3cc-8)//4))
def hook(p,k,target):
 v=struct.unpack_from('<I',b,p)[0]
 assert (p+8+4*v)%0x4000000==symbols[target]
 struct.pack_into('<I',b,p,(v&0xff000000)|(((sym[k]-p-8)//4)&0xffffff))
hook(0x5d3e4,'up','ascent')
for p in (0x5e8fc,0x5e918,0x5e964,0x5e9ac):hook(p,'box','cuboid')
for p in (0x5e944,0x5e990,0x5e9d0):hook(p,'face','panel')
for p in (0x5f0a8,0x5e600):hook(p,'cap','polygon')
base=0x18c3f48
for j in range(8):
 k=round(j*15/7)
 b[base+j*2560:base+(j+1)*2560]=b[base+k*2560:base+(k+1)*2560]
pos=base+25600
for j,px in enumerate(ground_images()):b[base+(8+j)*2560:base+(9+j)*2560]=px.tobytes()
for j,px in enumerate(images()):
 h,w=px.shape
 struct.pack_into('<IHHhh',b,sym['frames']+j*12,pos+0x8000000,w,h,w//2,h*[62,69,60,62][j]//100)
 b[pos:pos+px.size]=px.tobytes()
 pos+=px.size
print('free',base+40960-pos)
assert pos<=base+40960
(dest/'Diablo-Quarter-v0.8.1-P3-R21.gba').write_bytes(b)
print(hashlib.sha256(b).hexdigest())
