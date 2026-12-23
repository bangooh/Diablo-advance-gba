from pathlib import Path
import hashlib,struct,sys
b=bytearray(Path(sys.argv[1]).read_bytes())
assert hashlib.sha256(b).hexdigest()=='0986a66c9a03fe7d3c976cdf462f687c73d7df27a50a40318ac538bff25f0d4d'
def word(o,x):struct.pack_into('<I',b,o,x)
def bl(o,t):
 assert abs(t-o-8)<0x2000000 and (t-o)%4==0
 return 0xeb000000|(((t-o-8)//4)&0xffffff)
# Reserve the last 768 bytes of the second image cache for PCM.
for p in (0x1a2a308,0x1a2a30c,0x1a2a310,0x1a2a444,0x1a2a448,0x1a2a454,0x1a2a460):
 v=struct.unpack_from('<I',b,p)[0]-0x6017000
 assert 0<=v<=256
 word(p,0x203950c+v)
word(0x39254,0xe3500cb3)
for p in (0x3925c,0x39828):word(p,0xe3510c1d)
# Use the retired span fallback after the unconditional jump at 39824.
# Preserve live registers. Dispatch the species cue at action frame.
for hook,stub,reg,original in [(0x40628,0x39858,7,0xe1a00006),(0x44084,0x39878,8,bl(0x3988c,0x444a8))]:
 word(hook,bl(hook,stub))
 for j,v in enumerate([0xe92d500f,0xe5d0001c|(reg<<16),bl(stub+8,0x1a2c898),0xe8bd500f]):
  word(stub+j*4,v)
 if reg==7:
  word(stub+16,original);word(stub+20,0xe12fff1e)
 else:word(stub+16,bl(stub+16,0x444a8)-0x01000000)
word(0x44570,bl(0x44570,0x3f3ec))
import subprocess
subprocess.run(["gcc","-O3","-shared","-fPIC","decode.c","-o","dec.so"],check=True)
from cleanup import clean
clean(b)
subprocess.run(['gcc','-O2','project.c','-lm','-o','project'],check=True)
buf=subprocess.check_output(['./project',sys.argv[1]])
b[0x1d0630:0x1d0660]=buf[:48]
j=48
for i in range(4):
 o,w,h=struct.unpack_from('<IHH',buf,i*12)
 assert o+w*h<=21117 or (o==0x1f96b0+20986-0x1d0660 and w*h<=9460)
 b[0x1d0660+o:0x1d0660+o+w*h]=buf[j:j+w*h];j+=w*h
assert j==len(buf)
from barrel import fallback
fallback(b)
Path('Diablo-Quarter-v0.8.1-P3-R7.gba').write_bytes(b)
print(hashlib.sha256(b).hexdigest())
