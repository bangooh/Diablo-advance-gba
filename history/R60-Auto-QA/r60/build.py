from pathlib import Path
import subprocess as sp,struct,hashlib,sys
b=bytearray(Path('QR58Skills.gba').read_bytes())
assert hashlib.sha256(b).hexdigest()=='13d441a65157f1bb99f885a15e1da3d5578189b278b4e15d41c1f7e628b85631'
# GBA port spell_flat_colors[4] for class skills. Leave learned spell colors intact.
p=0x25de3c+93*2
assert b[p:p+8]==bytes(8)
struct.pack_into('<4H',b,p,0x475d,0x3275,0x1d8d,0x08a6)
for i in range(3*576):
 a=0x6fcb38+i
 tile=b[0x258afb+i%576]
 if 72<=tile<=75:tile+=21
 if tile in (76,77):tile=96
 x,y=i%24,i%576//24
 if x<2 or x>=22 or y<2 or y>=22 or b[a]==38:b[a]=tile
font=dict(zip('ABCDEFGHIJKLMNOPQRSTUVWXYZ',[0o25755,0o65656,0o34443,0o65556,0o74647,0o74644,0o34553,0o55755,0o72227,0o11152,0o55655,0o44447,0o57755,0o57775,0o25552,0o65644,0o25573,0o65655,0o74717,0o72222,0o55557,0o55552,0o55775,0o55255,0o55222,0o71247]))
def put(x,y,c):
 assert 0<=x<240 and 114<=y<158
 b[0x85948+y*240+x]=c
def label(x,y,s,c):
 for ch in s:
  if ch=='M':
   for j,v in enumerate([17,27,21,17,17]):
    for i in range(5):
     if v & (16>>i):put(x+i,y+j,c)
   x+=6
   continue
  for j in range(5):
   for i in range(3):
    if (font[ch]>>(14-j*3-i))&1:put(x+i,y+j,c)
  x+=4
def frame(x,y):
 for j in range(20):
  for i in range(30):
   col=208
   if i==0 or j==0:col=183 if (i+j)%4 else 180
   if i==29 or j==19:col=196
   if i in (0,29) and j in (0,19):col=175
   put(x+i,y+j,col)
frame(2,138)
label(9,139,'AUTO',170)
label(5,145,'POTION',170)
for y in range(3):
 for x in range(7+y,12-y):put(x,152+y,170)
def run(args):return sp.check_output(('arm-none-eabi-'+args).split()).decode()
run('gcc -mcpu=arm7tdmi -marm -Os -ffreestanding -fno-builtin -nostdlib -Wl,-Ttext=0x0845b500,-e,hud r60/hud.c -o hud60.elf')
run('objcopy -O binary -j .text -j .rodata hud60.elf hud60.bin')
code=Path('hud60.bin').read_bytes()
assert len(code)<=0x300
b[0x45b500:0x45b500+len(code)]=code
fn=next(int(l.split()[0],16) for l in run('nm hud60.elf').splitlines() if l.endswith(' T hud'))
struct.pack_into('<I',b,0x233b8,0xeb000000|((fn-0x80233c0)//4))
b[0x45ef08:0x45ef0a]=b'60'
Path(sys.argv[1]).write_bytes(b)
print(len(code),hashlib.sha256(b).hexdigest())
