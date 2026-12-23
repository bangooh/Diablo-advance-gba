"""Bake approved North Cottage B into existing 8-colour 3bpp material slots."""
from pathlib import Path
import json, struct
from PIL import Image, ImageDraw
R=Path(__file__).resolve().parents[2]
P=R/'source_assets/town_lower/specific'
pal=struct.unpack('<8H',(P/'palette.bgr555').read_bytes())
rgb=[tuple((v>>s&31)*255//31 for s in (0,5,10)) for v in pal]
# Seamless small coursed fieldstone; irregular widths, clear upper edges.
wall=Image.new('P',(32,32),1);d=ImageDraw.Draw(wall)
rows=[(0,6,[-5,5,16,25,37]),(6,13,[-1,10,19,33]),(13,19,[-6,3,14,24,36]),(19,26,[-2,8,20,33]),(26,32,[-5,5,15,26,37])]
for row,(y0,y1,xs) in enumerate(rows):
 for k,(x0,x1) in enumerate(zip(xs,xs[1:])):
  fill=2+(row+k)%2
  d.rectangle((x0+1,y0+1,x1-1,y1-1),fill=fill)
  d.line((x0+2,y0+1,x1-2,y0+1),fill=4)
  d.line((x1-1,y0+2,x1-1,y1-1),fill=1)
  if x1-x0>9:d.point((x0+4,y1-2),fill=1)
def panel():
 a=Image.new('P',(32,64));a.paste(wall,(0,0));a.paste(wall,(0,32));return a
window=panel();d=ImageDraw.Draw(window)
# Small recessed opening with subdued amber light; no oversized timber grid.
d.rectangle((9,18,23,38),fill=1);d.rectangle((10,19,22,36),fill=5)
d.rectangle((12,21,20,34),fill=0);d.rectangle((13,27,14,33),fill=6);d.line((14,29,14,32),fill=7)
d.line((17,21,17,34),fill=5);d.rectangle((8,37,24,39),fill=3);d.line((9,37,23,37),fill=4)
d.line((9,17,23,17),fill=3)
door=panel();d=ImageDraw.Draw(door)
d.rectangle((6,9,25,63),fill=0);d.rectangle((8,11,23,61),fill=5)
for x in (9,13,17,21):d.line((x,12,x,60),fill=1)
d.rectangle((5,8,26,11),fill=3);d.line((6,8,25,8),fill=4)
d.line((6,12,6,61),fill=3);d.line((25,12,25,61),fill=3)
for y in (28,49):
 d.rectangle((9,y,22,y+1),fill=1);d.point((10,y),fill=3);d.point((21,y),fill=3)
d.point((21,39),fill=4);d.rectangle((6,62,25,63),fill=3);d.line((7,62,24,62),fill=4)
def write(name,im):
 values=list(im.getdata());out=bytearray(len(values)*3//8)
 for i,v in enumerate(values):
  bit=i*3;out[bit//8]|=(v<<(bit%8))&255
  if bit%8>5:out[bit//8+1]|=v>>(8-bit%8)
 decoded=[((out[i*3//8]|((out[i*3//8+1] if i*3//8+1<len(out) else 0)<<8))>>(i*3%8))&7 for i in range(len(values))]
 assert decoded==values and max(values)<8
 (P/(name+'.3bpp')).write_bytes(out)
 im.putpalette([v for c in rgb for v in c]+[0]*744)
 im.convert('RGB').save(P/(name+'.png'))
for name,im in [('cottage-stone',wall),('cottage-window',window),('cottage-door',door)]:write(name,im)
(P/'cottage-b.json').write_text(json.dumps(dict(design='Approved B: original-inspired dark stone cottage with readable edges',palette='palette.bgr555',palette_base=151,material_ids=[11,12,13],packed_bytes=[384,768,768],runtime_geometry_change=False,extra_runtime_ram=0,notes=['Small irregular stones with one-pixel lit top edges','Narrow dark timber door and small inset window','Game-ready adaptation of concept, not extracted original art','ROM rebuild and emulator visual check still required']),indent=2)+'\n')
print('PASS 3bpp round-trip; 8 palette entries; same material dimensions; 1920 bytes total')
