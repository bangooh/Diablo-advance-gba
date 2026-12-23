exec(open('visual/cap.py').read().split("for j,k in enumerate([64,64")[0])
from PIL import ImageChops
a=BusRead32(0x300712c)
for z in range(10,69):
 for x in range(10,69):
  if all(BusRead8(a+80*(z+v)+x+u)==1 for v in range(-3,5) for u in range(-4,5)):break
 else:continue
 break
print('room',x,z)
x=x*256+128;y=z*256+128
for i in range(80):wr(0x28a6c+i*40,0)
wr(0x375c0,0);clear();place(x,y);wr(0x28a4c,0);wr(0x28a50,128);press(30)
b=snap()
for k in range(8):
 LoadState(b)
 if k:drops([(k,-300,0)])
 press(14);save('ref'+str(k))
 if k:
  def im(t):return Image.open(out/('ref'+str(t)+'.png')).crop((0,0,90,112))
  bb=ImageChops.difference(im(0),im(k)).getbbox()
  print(k,bb, (bb[2]-bb[0],bb[3]-bb[1]) if bb else None)
for j,cs in enumerate([[(2,-365,0),(3,-217,0),(4,245,0),(5,423,0)],[(1,-325,0),(6,298,0),(7,25,480)],[(4,-315,0),(5,305,0),(6,-490,420),(7,525,415),(2,-225,580),(3,240,580)]]):
 LoadState(b);drops(cs);press(14);save('loot'+str(j))
for cl in range(3):
 LoadState(b);wr(0x28a2c,cl);wr(0x28a50,0)
 for i,(dx,dy) in enumerate([(0,245),(300,410),(-360,470),(-440,80),(400,35)]):
  p=0x28a54+i*40
  for u in (p,p+16):wr(u,x+dx);wr(u+4,y+dy)
  wr(p+24,320*65537);wr(p+28,6);wr(p+32,128);wr(p+36,0)
 for j,k in enumerate([0,1,1,1,0,1,1,1,0,1,1,0,64,256,16,16,1,1]):
  press(12,k);save('fight%d-%02d'%(cl,j))
