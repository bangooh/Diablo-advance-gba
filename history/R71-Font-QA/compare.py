from PIL import Image,ImageDraw,ImageFont,ImageChops
from pathlib import Path
out=Image.new('RGB',(1488,1248),'#101114')
draw=ImageDraw.Draw(out)
bold='/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
for i,(v,desc) in enumerate([('70','3×5'),('71','5×5')]):
 x=16+736*i
 color='#cac9c9' if not i else '#f4ca83'
 draw.text((x+4,14),'R'+v+'   /   '+desc,fill=color,font=ImageFont.truetype(bold,32))
 for j,k in enumerate(['m90_30','m90_30','m54_0','entrance','m0_17']):
  im=Image.open(v+k+'.png')
  if not j:out.paste(im.resize((720,480),0),(x,70))
  else:out.paste(im.crop((49,126,193,160)).resize((720,170),0),(x,560+(j-1)*172))
out.save('../R71-Compare.png')
out.resize((744,624),0).save('thumb.png')
for p in Path('.').glob('70*.png'):
 if p.name=='70prop.png':continue
 a,b=[Image.open(v+p.name[2:]) for v in ['70','71']]
 d=ImageChops.difference(a,b).getbbox()
 if d:assert d[0]>=66 and d[1]>=128 and d[2]<=176 and d[3]<=158
 else:assert p.stem[2:] in ['start','idle','menu','back']
