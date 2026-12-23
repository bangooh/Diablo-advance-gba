from pathlib import Path
import subprocess as sp,sys,struct,hashlib
b=bytearray(Path(sys.argv[1]).read_bytes())
assert hashlib.sha256(b).hexdigest()=='112fe54049dc961083bb7a291f699e11f4965cf5cf37c30e32a4fbb4977d0682'
sp.check_call('arm-none-eabi-as -mcpu=arm7tdmi cycle.s -o cycle.o'.split())
sp.check_call('arm-none-eabi-objcopy -O binary -j .text cycle.o cycle.bin'.split())
code=Path('cycle.bin').read_bytes()
start=0x241d4
assert not any(b[start:0x2425c]) and start+len(code)<=0x2425c
b[start:start+len(code)]=code
# Reuse the world input guard, preserve menu priority and the press latch.
def put32(addr,v):struct.pack_into('<I',b,addr,v)
a=0x45b810
put32(a,0xea000000|(((start-a-8)//4)&0xffffff))
b[a+4:0x45b83c]=bytes(40)
# Native START menu entry and cancel to shortcuts
put32(0x26e94,0xeb001166)
put32(0x2b334,0xe3a01001)
b[0x45b8cc:0x45b8e0]=b'SELECT: QUICK SLOT\0\0'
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
for y in range(128,133):
 for x in range(209,237):put(x,y,208)
label(212,128,'SLOT',168)
exec(Path('link.py').read_text())
b[0x45ef08:0x45ef0a]=b'62'
assert len(b)==33554432
Path(sys.argv[2]).write_bytes(b)
print(hashlib.sha256(b).hexdigest())
