from PIL import Image,ImageDraw,ImageFont
from pathlib import Path
m=Image.new('RGB',(1470,754),'#171717')
d=ImageDraw.Draw(m)
for i,(version,label) in enumerate([('R18','거리별 조명'),('R19','용암 자체 발광')]):
 x=10+i*730
 d.text((x,13),version+'   ·   '+label,anchor='lt',font=ImageFont.truetype('/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc',27,index=1),fill='#eed5a2')
 for j,n in enumerate(['lava','lava2']):
  pic=Image.open(('' if i else '../../qa/')+n+'.png')
  m.paste(pic.crop((0,0,240,112)).resize((720,336),0),(x,58+j*346))
m.save('R19-Lava.png')
