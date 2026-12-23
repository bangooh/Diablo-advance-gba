from views import *
from PIL import ImageDraw,ImageFont
v=np.fromfile('r22/palette.bin','<u2')
pal=np.array([[(int(k)>>s&31)*255//31 for s in (0,5,10)] for k in v],np.uint8)
pal[255]=[26,29,33]
sheet=Image.new('RGB',(1000,464),(26,29,33))
d=ImageDraw.Draw(sheet)
for i,(p,x,y) in enumerate(make()):
 u=i%4*250;v=i//4*232
 im=Image.fromarray(pal[p])
 sheet.paste(im.resize((im.width*3,im.height*3),0),(u+125-x*3,v+128-y*3))
 d.text((u+125,v+195),str(45*i)+'°',font=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf',21),anchor='mm',fill='#e3c18c')
sheet.save('r22/R22-Cathedral.png')
