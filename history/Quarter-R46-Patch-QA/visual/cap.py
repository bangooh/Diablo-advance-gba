from mg import *
from pathlib import Path
from PIL import Image
import os,sys,struct
sys.stdout=os.fdopen(os.dup(1),'w',1);os.dup2(os.open('/dev/null',1),1)
rom=sys.argv[1];out=Path('visual')/Path(rom).stem;out.mkdir(exist_ok=True)
boot(rom);seq(open('r32/start').read());press(140)
def save(name):
 im=Image.frombytes('RGBA',(240,160),bytes(pic)).convert('RGB');im.save(out/(name+'.png'))
def place(x,y):
 for a,v in [(0x25f98,x),(0x25f94,y),(0x32340,x*256),(0x32344,y*256)]:wr(a,v)
def drops(coords):
 x,y=rd(0x25f98),rd(0x25f94)
 for i,(k,dx,dy) in enumerate(coords):
  wr(0x39fb0+8*i,x+dx+((y+dy)<<16));wr(0x39fb4+8*i,1+(k<<16)+([0,9,15,15,12,12,12,12][k]<<24))
 wr(0x3a0c0,len(coords))
def clear():
 for i in range(16):wr(0x39fb4+8*i,0)
 wr(0x3a0c0,0)
save('town')
for j,k in enumerate([64,16,256,64,32,128]):
 press(35,k);save('walk'+str(j))
place(17*256+128,58*256+128);press(12);press(12,1);press(180);save('entry')
print(rd(0x25fac),rd(0x25f98),rd(0x25f94),rd(0x28a4c))
for j,k in enumerate([64,64,16,64,1,1,256,64,32,1,1,128]):
 press(36,k);save('play'+str(j))
for i in range(80):wr(0x28a6c+i*40,0)
wr(0x375c0,0);clear();wr(0x28a4c,0);wr(0x28a50,128)
place(11904,7808);press(60)
b=snap()
for i,coords in enumerate([[],[(4,-330,0),(5,330,0),(6,-350,390),(1,0,365),(2,235,320),(3,340,-240),(7,-230,-240)],[(4,-300,450),(4,-300,0),(4,-300,-300),(2,300,450),(2,300,0),(2,300,-300)]]):
 LoadState(b);drops(coords);press(20);save('d'+str(i))
