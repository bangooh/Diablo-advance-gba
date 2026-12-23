from pathlib import Path
from PIL import Image
import json,math
r=Path(__file__).resolve().parent;spec=json.loads((r/'idle-feet-patches.json').read_text());checked=0
for cls in (0,2):
 for d in range(8):
  patches=[p for p in spec['patches'] if p['bank']==('warrior' if cls==0 else 'ranged') and p['direction']==d]
  if not patches:continue
  box=patches[0]['box'];assert all(p['box']==box for p in patches)
  if cls==0:sw,sh,w,h,left,top=122,99,130,106,55,0
  else:
   scale=465*200*256//(870*99);sw,sh=101,87;w=sw*scale//256;h=sh*scale//256;left=120-59*scale//256;top=102-87*scale//256
  stepx=sw*65536//w;stepy=sh*65536//h
  x0=left+math.ceil(box[0]*65536/stepx);x1=left+math.ceil(box[2]*65536/stepx);y0=top+math.ceil(box[1]*65536/stepy);y1=top+math.ceil(box[3]*65536/stepy)
  ref=None
  for frame in range(10 if cls==0 else 8):
   im=Image.open(r/'build'/f'idle-v032-c{cls}-d{d}-f{frame:02}.ppm');p=im.crop((x0,y0,x1,y1)).tobytes()
   if ref is None:ref=p
   assert p==ref,(cls,d,frame,'native foot pixels moved');checked+=1
print('PASS',checked,'native idle foot patches are pixel-identical across their animation, in all eight directions')
