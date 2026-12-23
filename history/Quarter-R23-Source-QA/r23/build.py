from views import *
from hashlib import sha256
import subprocess
root=Path('r23')
b=bytearray(next(Path('r22').glob('*R22.gba')).read_bytes())
assert sha256(b).hexdigest()=='5a9a968d349de1c10b89a6e70f2c395a7ec7d2e85d82671ae6a9d4f17044e680'
def cmd(s):return subprocess.check_output(('arm-none-eabi-'+s).split(),cwd=root)
cmd('as -mcpu=arm7tdmi portals.s -o a.o')
cmd('ld -Ttext=0x805f488 -e floor --defsym=cathedral=0x805f304 --defsym=sight=0x806eec4 --defsym=old=0x80abd68 --defsym=resume=0x805ea3c --defsym=poly=0x806efbc --defsym=size_next=0x805fab4 a.o -o a.elf')
cmd('objcopy -O binary a.elf a.bin')
sym={k:int(a,16)-0x8000000 for a,t,k in (r.split()for r in cmd('nm a.elf').decode().splitlines()if len(r.split())==3)}
code=(root/'a.bin').read_bytes()
assert len(code)<=0x5f99c-0x5f488
b[0x5f488:0x5f488+len(code)]=code
def branch(a,k,link=0):struct.pack_into('<I',b,a,(0xeb000000 if link else 0xea000000)|(((sym[k]-a-8)//4)&0xffffff))
branch(0x5f2bc,"test_sight",1)
branch(0x232d8,'floor',1);branch(0x5ea38,'select');branch(0x5f2f8,'scale');branch(0x5ec60,'side',1);branch(0x5ea80,'cap')
struct.pack_into('<I',b,0x5e9f8,0xe1a00000)
rows=[]
for i in range(8):
 p,w,h,x,y=struct.unpack_from('<IHHhh',b,0x5f41c+12*i)
 rows.append((np.frombuffer(b,'u1',w*h,p-0x8000000).reshape(h,w).copy(),x,y))
for t in (2,3,4):rows.extend(make(t))
banks=[]
for start in [0x18b9f48,0x18c3f48]:
 for i,j in enumerate([0,2,4,5,7]):b[start+i*2560:start+(i+1)*2560]=b[start+j*2560:start+(j+1)*2560]
 banks.append([start+5*2560,11*2560])
print([sum(r[0].size for r in rows[n:n+8])for n in range(0,32,8)])
from PIL import ImageDraw,ImageFont
im=Image.new('RGB',(1024,696),'#191c20');draw=ImageDraw.Draw(im);pal[255]=[25,28,32]
for i in sorted(range(32),key=lambda i:-rows[i][0].size):
 px,x,y=rows[i];h,w=px.shape
 q=max(banks,key=lambda k:k[1]);addr=q[0];q[0]+=px.size;q[1]-=px.size
 struct.pack_into('<IHHhh',b,sym['frames']+12*i,addr+0x8000000,w,h,x,y)
 b[addr:addr+px.size]=px.tobytes()
 f=1 if i<8 else 2
 im.paste(Image.fromarray(pal[px]).resize((w*f,h*f),0),(64+i%8*128-w*f//2,94+i//8*161-h*f//2))
for j in range(8):draw.text((64+128*j,16),str(45*j)+'°',font=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf',18),anchor='mm',fill='#ebce9a')
im.save('r23/R23-Stairs.png')
print(banks)
assert min(k[1]for k in banks)>=0
(root/'Diablo-Quarter-v0.8.1-P3-R23.gba').write_bytes(b)
print(sha256(b).hexdigest())
