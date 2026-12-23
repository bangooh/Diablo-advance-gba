import numpy as np,glob,struct
from PIL import Image
b=open('base.gba','rb').read()
v=np.fromfile('palette.bin','<u2');pal=np.array([[(int(k)>>s&31)*255//31 for s in (0,5,10)]for k in v],np.uint8)
def tile(p):
 return Image.fromarray(pal[np.frombuffer(b,'u1',2560,p).reshape(80,32)])
if __name__=='__main__':
 for i in range(32):
  p=0x18d7f98+i*40960
  tile(p).resize((64,160),0).save(f'w{i}.png')
 for p in range(0x58000,0x5c000,4):
  k=struct.unpack_from('<I',b,p)[0]
  if 0x9700000<=k<0x9a40000: print(hex(p),hex(k))
