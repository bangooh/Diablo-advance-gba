from PIL import Image,ImageDraw,ImageChops,ImageFont
from pathlib import Path
out=Image.new('RGB',(1476,880),'#151311')
d=ImageDraw.Draw(out)
f=ImageFont.truetype('/usr/share/fonts/truetype/artifacts/inter/Inter_700Bold.ttf',22)
def title(x,y,text):d.text((x,y),text,font=f,fill='#ebcc90')
a,b=[Image.frombytes('RGBA',(240,160),Path('demo52/'+n+'.rgb').read_bytes()).convert('RGB') for n in ['QR51HQ','QR52Info']]
diff=ImageChops.difference(a,b);print(diff.getbbox());assert diff.getbbox()[1]>=135
for j,(im,h) in enumerate([(a,'R51'),(b,'R52')]):
 x=12+732*j
 title(x,10,h)
 out.paste(im.resize((720,480),0),(x,44))
for i,(key,head) in enumerate([('idle','Hero'),('cain','Town'),('down','Stairs'),('chest','Chest'),('gold','Ground item'),('taken','Pickup')]):
 x=12+i%3*488;y=540+i//3*170
 title(x,y,head)
 im=Image.open(key+'.png').crop((0,99,240,160))
 out.paste(im.resize((480,122),0),(x,y+35))
out.save('R52-Compare.png')
