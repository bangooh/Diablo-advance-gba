"""Extract the original Diablo control panel for a static GBA appearance test."""
import sys,struct
from pathlib import Path
from PIL import Image
import mpyq
from extract_assets import read_mpq
m=mpyq.MPQArchive(sys.argv[1],listfile=False)
name=r'CtrlPan\Panel8.CEL';palname=r'levels\l1data\l1_1.pal'
data=read_mpq(m,name);pal=read_mpq(m,palname);m.file.close()
count,a,b=struct.unpack_from('<III',data)
assert count==1 and b==len(data)
raw=data[a:b];pixels=[];i=0
while i<len(raw):
 n=raw[i];i+=1
 if n>=128:pixels.extend([0]*(256-n))
 else:pixels.extend(raw[i:i+n]);i+=n
assert len(pixels)==640*144
im=Image.frombytes('P',(640,144),bytes(pixels)).transpose(Image.Transpose.FLIP_TOP_BOTTOM)
im.putpalette(pal)
small=im.resize((240,54),Image.Resampling.NEAREST)
rgb=small.convert('RGB');quant=rgb.quantize(colors=88,method=Image.Quantize.MEDIANCUT)
qp=quant.getpalette();qp += [0]*(264-len(qp));colors=[(qp[i*3]>>3)|((qp[i*3+1]>>3)<<5)|((qp[i*3+2]>>3)<<10) for i in range(88)]
idx=list(quant.getdata());original=list(small.getdata())
mapped=[i+168 for i in idx];packed=[];masks=[]
for y in range(54):
 for x in range(0,240,2):
  at=y*240+x
  packed.append(mapped[at]|(mapped[at+1]<<8))
  masks.append((255 if original[at]!=0 else 0)|(65280 if original[at+1]!=0 else 0))
Path('panel_assets.h').write_text(
 'static const u16 panelPalette[88]={'+','.join(map(str,colors))+'};\n'+
 'static const u16 panelPixels[6480]={'+','.join(map(str,packed))+'};\n'+
 'static const u16 panelTopMask[720]={'+','.join(map(str,masks[:720]))+'};\n')
