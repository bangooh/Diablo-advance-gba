from pathlib import Path
import sys,struct
from PIL import Image
R=Path(__file__).resolve().parent;sys.path[:0]=[str(R),str(R/'tools'),str(R/'tools/vendor/mpyq')]
import mpyq
from extract_assets import read_mpq,tile_frame
arc=mpyq.MPQArchive(sys.argv[1],listfile=False)
f={n:read_mpq(arc,'levels\\towndata\\'+n) for n in ['town.cel','town.min','town.til','town.pal','sector4s.dun']}
grid=[[0]*46 for _ in range(46)];data=f['sector4s.dun']
for y in range(23):
 for x in range(23):
  n=struct.unpack_from('<H',data,4+(y*23+x)*2)[0];v=[a+1 for a in struct.unpack_from('<4H',f['town.til'],(n-1)*8)] if n else [0]*4
  for k,a in enumerate(v):grid[2*y+k//2][2*x+k%2]=a
images={}
for n in set(v for row in grid for v in row):
 im=Image.new('P',(64,256),0)
 if n:
  for j,w in enumerate(struct.unpack_from('<16H',f['town.min'],(n-1)*32)):
   t=tile_frame(f['town.cel'],w);im.paste(t,((j&1)*32,j//2*32),t.point(lambda c:255 if c else 0,'1'))
 images[n]=im
source=Image.new('P',(3072,1664),0);source.putpalette(f['town.pal'])
for x,y in sorted(((x,y) for y in range(40) for x in range(40)),key=sum):
 im=images[grid[y][x]].resize((32,128),Image.Resampling.NEAREST);source.paste(im,(1536+(x-y)*16-16,(x+y)*8),im.point(lambda v:255 if v else 0,'1'))
from PIL import ImageFilter
import json
def save(path, pixels):
    values = list(pixels)
    assert len(values)%8 == 0 and min(values)>=0 and max(values)<8
    path.write_bytes(sum(v << (3*i) for i,v in enumerate(values)).to_bytes(len(values)*3//8,'little'))

root = R/'source_assets'
p = root/'town_lower'
for name, values in json.loads((root/'palettes.json').read_text()).items():
    (p/name).parent.mkdir(exist_ok=True)
    (p/name).write_bytes(struct.pack('<8H', *values))
for file in list(p.glob('*.png'))+list((p/'cathedral').glob('*.png')):
    image = Image.open(file)
    assert image.mode == 'P'
    save(file.with_name(file.stem.split('-')[0]+'.3bpp'), image.getdata())

# Quantize staggered blocks using the original wall's median-filtered luminance.
masonry = root/'cathedral_brick_review'
masonry.mkdir(exist_ok=True)
quad = (1560,325,1560,351,1588,337,1588,311)
patch = source.convert('RGB').transform((32,32),Image.Transform.QUAD,quad,Image.Resampling.NEAREST)
tone = [sum(c) for c in patch.filter(ImageFilter.MedianFilter(3)).getdata()]
threshold = sorted(tone)[665]
values = []
for i,t in enumerate(tone):
    y,x = divmod(i,32)
    u = (x+(4 if (y//4)&1 else 0))%8
    color = 2 if y%4==0 or u==0 else 6 if y%4==1 or u==1 else 4 if y%4==3 or u==7 else 5+int(t>threshold)
    values.append(color)
save(masonry/'stone-candidate.3bpp', values)
(masonry/'mapping.json').write_text(json.dumps(dict(palette_indices=[151,152,153,154,164,163,160,159])))

for name, box in [('smith-window',(5,27,14,58)), ('adria-wood',None),
                  ('adria-window',(10,23,14,35)), ('adria-door',(7,25,10,64))]:
    base = Image.open(p/('stone-8.png' if name.startswith('smith') else 'wood-8.png'))
    house = struct.unpack('<8H',(p/'palette-8.bgr555').read_bytes())
    colors = [tuple(((c>>shift)&31)*255/31 for shift in (0,5,10)) for c in house]
    def nearest(rgb):
        return min(range(8),key=lambda i:sum((a-b)**2 for a,b in zip(rgb,colors[i])))
    base.putdata([nearest(rgb) for rgb in base.convert('RGB').getdata()])
    tile = Image.new('P',(32,64 if box else 32))
    tile.paste(base,(0,0))
    tile.paste(base,(0,32))
    def rect(left,top,right,bottom,v):
        tile.paste(v,(left,top,right,bottom))
    if box:
        x,r,y,bottom = box
        rect(x-2,y,r+2,bottom,1)
        rect(x,y,r,bottom,5)
        rect(x-2,y-2,r+2,y,0)
        rect(x-2,min(bottom,62),r+2,min(bottom+2,64),0)
        rect(r-3,y+2,r-1,bottom-2,7)
        if name=='adria-window':
            rect(16,y,18,bottom,1)
        if name=='adria-door':
            for i in range(x+2,r-3,4):
                rect(i,y+2,i+1,bottom,2)
            rect(x,30,r-3,32,1)
    else:
        for i in range(0,32,8):
            rect(i,0,i+1,32,4)
            rect(i+1,0,i+2,32,1)
    save(p/'specific'/(name+'.3bpp'), tile.getdata())
