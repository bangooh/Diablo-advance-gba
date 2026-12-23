from rectify import wall,bowl
from assets import *
import subprocess as sp,hashlib
from scipy.ndimage import map_coordinates,distance_transform_edt
rom=bytearray(Path('base.gba').read_bytes())
assert hashlib.sha256(rom).hexdigest()=='35a150e29708e287d2fc475f52b2ef3f9e16edd8199846152e8e410e660f40a1'
pal=np.frombuffer(fetch('levels\\l1data\\l1.pal'),np.uint8).reshape(-1,3).astype(float)
v=np.fromfile('palette.bin','<u2');gba=np.array([[(int(k)>>s&31)*255//31 for s in (0,5,10)] for k in v[:168]],dtype='i')
def uv(a,coords,h,w):
 a=a[tuple(distance_transform_edt(a==0,return_distances=False,return_indices=True))]
 y,x=np.indices((h,w));x=x/(w-1);y=y/(h-1)
 p,q,r,s=np.array(coords)
 xyz=p[:,None,None]*(1-x)*(1-y)+q[:,None,None]*x*(1-y)+r[:,None,None]*x*y+s[:,None,None]*(1-x)*y
 return np.stack([map_coordinates(c,xyz[::-1],order=1,mode='nearest') for c in pal[a].transpose(2,0,1)],2)
def atlas(k,j):
 if k!="bcase":return wall(k,j).tobytes()
 a=list(frames(k))[j][0]
 if k=='rshrineg':a=a[:,::-1]
 if k=='bcase':
  front=[(12,21),(43,6),(43,52),(12,68)]
  side=[(1,15),(11,21),(11,68),(1,62)]
  top=[(11,20),(44,5),(33,0),(3,11)]
 else:
  front=[(10,21),(39,6),(39,53),(10,67)]
  side=[(5,17),(10,20),(10,66),(5,63)]
  top=[(10,19),(40,5),(32,1),(6,13)]
 t=np.zeros((49,32,3))
 t[:41,:24]=uv(a,front,41,24)*1.10
 t[:41,24:]=uv(a,side,41,8)*.91
 t[41:,:24]=uv(a,top,8,24)*1.28
 t[41:,24:]=t[41:,23:24]
 return ((t[:,:,None]-gba)**2).sum(3).argmin(2).astype('u1').tobytes()
def wr(p,*s):struct.pack_into('<%dI'%len(s),rom,p,*s)
def br(p,t,code=0xea000000):return code|(((t-p-8)//4)&0xffffff)
def put(p,b):rom[p:p+len(b)]=b
sp.run(['bash','cc'],check=True)
code=Path('box.bin').read_bytes();assert len(code)<=552
put(0x1ff11d8,code)
code=Path('draw.bin').read_bytes();assert len(code)<=176 and rom[0x1ff0450:0x1ff0500]==b'\xff'*176;put(0x1ff0450,code)
tab=0x1ff0eb0;put(tab,rom[0x18d7f48:0x18d7f48+80]);wr(0x5f034,0x8000000+tab)
for i,(k,j) in enumerate([('bcase',2),('bcase',0),('lshrineg',0),('rshrineg',0)]):
 p=[0x2040ca,0x1f7920][i//2]+1568*(i%2)
 put(p,atlas(k,j));wr(tab+80+i*4,0x8000000+p)
p=0x1ff0f20
wr(0x53d84,br(0x53d84,p,0xeb000000))
wr(p,0xe5d03004,0xe353001b,br(p+8,0x1ff0d40,0x1a000000),0xe3a03000,0xe59fc000,0xe12fff1c,0x9ff11d9)
Path('isolated.gba').write_bytes(rom)
p=0x1ff0f40
code=Path('place.bin').read_bytes();assert len(code)<=532 and rom[0x1ff08ec:0x1ff0b00]==b'\xff'*532
put(0x1ff08ec,code)
wr(0x53d94,br(0x53d94,p))
wr(p,0xe59fc00c,0xe1a0e00f,0xe12fff1c,0xe59f0004,br(p+16,0x53d98),0x9ff08ed,0x2029a98)
for loc,name,n in [(0x1ff0c98,"choose",104),(0x1ff0f60,"round",160)]:
 code=Path(name+".bin").read_bytes();assert len(code)<=n and rom[loc:loc+n]==b"\xff"*n;put(loc,code)
for loc,name,n in [(0x1f7648,"goatshrn",760),(0x203ea9,"cauldren",583)]:
 data=bowl(name,0)[1];assert len(data)<=n;put(loc,data)
Path('Diablo-Quarter-v0.8.1-P3-R14.gba').write_bytes(rom)
