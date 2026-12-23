"""Rectify original smithy/hut wall planes into shared-house 8-colour tiles."""
from pathlib import Path
import sys,struct,json
import numpy as np
from PIL import Image
R=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(R),str(R/'tools'),str(R/'tools/vendor/mpyq')]
import mpyq
from extract_assets import read_mpq,tile_frame
arc=mpyq.MPQArchive(sys.argv[1],listfile=False)
f={n:read_mpq(arc,'levels\\towndata\\'+n) for n in ['town.cel','town.min','town.til','town.pal','sector1s.dun','sector2s.dun']}
source=Image.new('P',(3072,1664));source.putpalette(f['town.pal']);grid={}
for sec,ox,oy in [(1,46,46),(2,46,0)]:
 data=f[f'sector{sec}s.dun'];w,h=struct.unpack_from('<HH',data)
 for y in range(h):
  for x in range(w):
   n=struct.unpack_from('<H',data,4+(y*w+x)*2)[0]
   vals=[v+1 for v in struct.unpack_from('<4H',f['town.til'],(n-1)*8)] if n else [0]*4
   for k,v in enumerate(vals):grid[ox+2*x+(k&1),oy+2*y+(k>>1)]=v
for x,y in sorted(grid,key=sum):
 n=grid[x,y]
 if not n:continue
 tile=Image.new('P',(64,256))
 for j,q in enumerate(struct.unpack_from('<16H',f['town.min'],(n-1)*32)):
  a=tile_frame(f['town.cel'],q);tile.paste(a,((j&1)*32,(j//2)*32),a.point(lambda v:255 if v else 0,'1'))
 tile=tile.resize((32,128),Image.Resampling.NEAREST)
 source.paste(tile,(1536+(x-y)*16-16,(x+y)*8),tile.point(lambda v:255 if v else 0,'1'))
source=source.convert('RGB');p=R/'source_assets/town_lower';out=p/'specific'
pal=struct.unpack('<8H',(p/'palette-8.bgr555').read_bytes());rgb=np.array([[(v>>s&31)*255/31 for s in (0,5,10)] for v in pal])
# UL, LL, LR, UR in the original half-size sector composite; roofs excluded.
quads={
 'smith-stone':(32,(1603,1108,1603,1126,1665,1157,1665,1139)),
 'smith-window':(64,(1545,1114,1545,1135,1587,1115,1587,1095)),
 'adria-wood':(32,(2468,862,2468,891,2478,888,2478,859)),
 'adria-window':(64,(2498,852,2498,887,2524,879,2524,844)),
 'adria-door':(64,(2475,861,2475,905,2502,897,2502,853))}
def tile(name):
 im=Image.open(p/(name+'-8.png')).convert('RGB')
 return ((np.array(im)[:,:,None,:]-rgb)**2).sum(3).argmin(2).astype(np.uint8)
wood=tile('wood');stone=tile('stone')
for name,(h,q) in quads.items():
 im=source.transform((32,h),Image.Transform.QUAD,q,Image.Resampling.NEAREST)
 target=np.minimum(255,np.array(im,dtype=float)*1.25)
 ix=((target[:,:,None,:]-rgb)**2).sum(3).argmin(2).astype(np.uint8)
 # Reconstruct clean wall planes from source features. Reuse the approved
 # house stone/timber units instead of baking foreground branches or eaves.
 ix=np.tile(stone if name.startswith('smith') else wood,(h//32,1))
 if name=='adria-wood':
  ix[:,::8]=4;ix[:,1::8]=1
 if name in ('smith-window','adria-window','adria-door'):
  # Original workshop opening / narrow hut window / timber doorway.
  x0,x1,y0,y1=(5,27,14,58) if name=='smith-window' else (10,23,14,35) if name=='adria-window' else (7,25,10,64)
  ix[y0:y1,max(0,x0-2):x1+2]=1
  ix[y0:y1,x0:x1]=5
  ix[max(0,y0-2):y0,x0-2:x1+2]=0
  ix[min(y1,h-2):min(y1+2,h),x0-2:x1+2]=0
  # Muted warm interior side light seen in the original; leave recess dark.
  ix[y0+2:y1-2,x1-3:x1-1]=7
  if name=='adria-window':ix[y0:y1,16:18]=1
  if name=='adria-door':
   for x in range(x0+2,x1-3,4):ix[y0+2:y1,x:x+1]=2
   ix[30:32,x0:x1-3]=1
 Image.fromarray(rgb[ix].astype(np.uint8)).save(out/(name+'.png'))
 raw=bytearray((32*h*3+7)//8)
 for i,v in enumerate(ix.flat):
  bit=i*3;raw[bit//8]|=int(v)<<(bit%8)&255
  if bit%8>5:raw[bit//8+1]|=int(v)>>(8-bit%8)
 (out/(name+'.3bpp')).write_bytes(raw)
(out/'source-planes.json').write_text(json.dumps(dict(source='DIABDAT.MPQ original town CEL/MIN/sector1/sector2',palette='../palette-8.bgr555',palette_base=143,method='Source opening proportions and warm side light reconstructed on shared house stone/wood tiles; eaves and foreground branches excluded',planes=quads),indent=2)+'\n')
