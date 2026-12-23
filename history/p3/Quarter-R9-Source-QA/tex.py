from pathlib import Path
from names import *
from PIL import Image
import numpy as np,collections
val=np.frombuffer(Path('base.gba').read_bytes(),'<u4',20,0x18d7f48)-0x8000000
v=np.frombuffer(Path('palette.bin').read_bytes(),'<u2',256,0)
pal=np.array([[(int(k)>>s&31)*255//31 for s in (0,5,10)]for k in v],np.uint8)
if __name__=='__main__':
 for i,a in enumerate(val):
  pix=np.frombuffer(d,np.uint8,2560,int(a)).reshape(80,32)
  print(i,hex(a),len(set(pix.flatten())))
  Image.fromarray(pal[pix]).resize((96,240),0).save('t%d.png'%i)
