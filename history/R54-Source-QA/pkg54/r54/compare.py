from PIL import Image,ImageDraw,ImageFont,ImageChops
from pathlib import Path
out=Image.new('RGB',(1248,640),'#141312')
d=ImageDraw.Draw(out)
font=ImageFont.truetype('/usr/share/fonts/truetype/artifacts/inter/Inter_700Bold.ttf',22)
a=Image.open('demo54/old.png')
b=Image.open('demo54/a7.png')
print('difference',ImageChops.difference(a,b).getbbox())
for i,(image,label) in enumerate([(a,'R53'),(b,'R54')]):
 x=16+616*i
 d.text((x,10),label,fill='#e9c987',font=font)
 out.paste(image.resize((600,400),0),(x,44))
 out.paste(image.crop((45,114,195,160)).resize((600,184),0),(x,450))
out.save('R54-Frame.png')
for f in Path('demo54').glob('a?.png'):
 im=Image.open(f)
 assert im.crop((62,158,180,160)).tobytes()==b.crop((62,158,180,160)).tobytes(),f
print('bottom edge identical for 8 cases')
