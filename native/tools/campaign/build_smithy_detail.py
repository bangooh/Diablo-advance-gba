"""Approved roofless smithy: reusable framed wall and baked workshop panel."""
from pathlib import Path
import json,struct
import numpy as np
from PIL import Image,ImageDraw
R=Path(__file__).resolve().parents[2];P=R/'source_assets/town_lower/smithy';P.mkdir(exist_ok=True)
house=list(struct.unpack('<8H',(P.parent/'palette-8.bgr555').read_bytes()))
colors=[tuple((v>>s&31)*255//31 for s in (0,5,10)) for v in house]
# Structural wall unit: 32x64, one post per repeat; no extra wall geometry.
a=Image.new('P',(32,64),2);d=ImageDraw.Draw(a)
d.rectangle((0,0,31,5),fill=1);d.line((0,1,31,1),fill=0);d.line((0,5,31,5),fill=5)
d.rectangle((0,6,3,63),fill=1);d.line((1,6,1,63),fill=0);d.line((3,6,3,63),fill=5)
d.rectangle((4,44,31,63),fill=1)
for y in (45,51,57):
 d.line((4,y,31,y),fill=5)
 for x in range(4+(6 if y==51 else 0),32,12):
  d.line((x,y,x,y+5),fill=5);d.line((x+1,y+1,min(x+10,31),y+1),fill=0)
d.line((4,42,31,42),fill=0);d.line((4,43,31,43),fill=5)
for x,y in [(9,13),(23,22),(15,36),(26,31)]:d.point((x,y),fill=1)
def save(name,im,palette):
 vals=list(im.getdata());raw=bytearray(len(vals)*3//8)
 for i,v in enumerate(vals):
  bit=i*3;raw[bit//8]|=v<<(bit%8)&255
  if bit%8>5:raw[bit//8+1]|=v>>(8-bit%8)
 (P/(name+'.3bpp')).write_bytes(raw)
 im.putpalette([v for c in palette for v in c]+[0]*(768-3*len(palette)));im.convert('RGB').save(P/(name+'.png'))
save('wall',a,colors)
# Eight colours for dark recess, timber, stone, iron and restrained embers.
colors2=[(16,16,16),(32,24,24),(64,48,32),(40,40,48),(72,72,72),(48,32,24),(112,32,8),(184,88,24)]
a=Image.new('P',(32,64),0);d=ImageDraw.Draw(a)
d.rectangle((0,0,31,4),fill=2);d.line((0,4,31,4),fill=5)
for x in (0,30):d.rectangle((x,5,x+1,63),fill=2)
# Low stone base, soot-dark recess; forge on the right, tools on the left.
d.rectangle((2,51,29,63),fill=1)
d.rectangle((19,20,29,55),fill=3);d.rectangle((22,12,27,20),fill=3)
for y in range(14,56,5):d.line((19 if y>20 else 22,y,29 if y>20 else 27,y),fill=0)
d.rectangle((20,31,28,43),fill=0);d.rectangle((21,40,27,42),fill=6)
for x,y in [(22,38),(24,36),(26,39)]:d.line((x,y,x,41),fill=7)
d.line((19,44,29,44),fill=4)
# Hammer and tongs: readable silhouettes at source resolution.
d.rectangle((5,12,8,14),fill=4);d.line((7,15,7,26),fill=2)
d.line((12,12,12,18),fill=4);d.line((14,12,14,18),fill=4)
d.line((12,18,15,25),fill=3);d.line((14,18,11,25),fill=3)
# Anvil and short stump, baked into the rear panel: no runtime 3D or AI.
d.rectangle((8,48,13,58),fill=5);d.rectangle((7,57,14,59),fill=2)
d.polygon([(7,38),(13,38),(14,39),(12,42),(11,42),(11,46),(12,49),(8,49),(9,45),(9,42),(8,42)],fill=3)
d.line((7,38,13,38),fill=4)
save('workshop',a,colors2)
(P/'mapping.json').write_text(json.dumps({'wall_palette':'../palette-8.bgr555','workshop_rgb':colors2,'dimensions':[32,64],'approval':'User approved roofless smithy design preview','features':['repeating posts and top beam','stone foundation','forge embers','anvil silhouette','wall tools'],'rendering':'baked panel features; no animated light or runtime object cost'},indent=2)+'\n')
