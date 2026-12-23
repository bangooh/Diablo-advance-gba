from pathlib import Path
import subprocess as sp,struct,hashlib
b=bytearray(Path('QR55Info.gba').read_bytes())
assert hashlib.sha256(b).hexdigest()=='2233359f7451fc05e7b636562b13cdbc3697c9014dc27050df600feab11c090c'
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
frame(2,115);frame(208,115);frame(2,138)
label(7,116,'START',170)
label(8,127,'MENU',168)
for x in range(7,27):put(x,124,192)
for x in (16,17):put(x,124,170)
label(213,116,'SELECT',170)
for dx,dy in [(0,-2),(1,-1),(2,0),(1,1),(0,2)]:put(209+dx,118+dy,170)
label(213,122,'QUICK',168)
label(213,128,'SKILL',168)
label(9,139,'AUTO',170)
label(5,146,'HP',174)
label(5,152,'MP',171)
def run(args):return sp.check_output(('arm-none-eabi-'+args).split()).decode()
run('gcc -mcpu=arm7tdmi -marm -Os -ffreestanding -fno-builtin -nostdlib -Wl,-Ttext=0x0845b500,-e,hud r56/hud.c -o hud56.elf')
run('objcopy -O binary -j .text -j .rodata hud56.elf hud56.bin')
code=Path('hud56.bin').read_bytes()
assert len(code)<=0xb00
b[0x45b500:0x45b500+len(code)]=code
fn=next(int(l.split()[0],16) for l in run('nm hud56.elf').splitlines() if l.endswith(' T hud'))
assert struct.unpack_from('<I',b,0x233b8)[0]==0xeb10d2fc
struct.pack_into('<I',b,0x233b8,0xeb000000|((fn-0x80233c0)//4))
b[0x45ef08:0x45ef0a]=b'56'
Path('QR56Info.gba').write_bytes(b)
