from PIL import Image, ImageDraw, ImageFont,ImageChops
from pathlib import Path as P
out=Image.new('RGB',(1476,1040),'#151311')
d=ImageDraw.Draw(out)
f=ImageFont.truetype('/usr/share/fonts/truetype/artifacts/inter/Inter_700Bold.ttf',22)
def place(path,title,x,y,w,h):
 d.text((x,y),title,font=f,fill='#ebcc90')
 im=Image.open(path+'.png').convert('RGB')
 out.paste(im.crop((0,160-h,240,160)).resize((w,w*h//240),0),(x,y+34))
for i,(key,caption) in enumerate([('old','R52'),('a3','R53')]):
 place('demo53/'+key,caption,12+732*i,8,720,160)
for i,(key,caption) in enumerate([('demo53/a1','14 kills'),('demo53/a2','15 kills'),('demo53/a3','30 kills'),('demo53/a5','Boss'),('demo53/a7','Resistance and immunity'),('bench53/cain','Town'),('bench53/entrance','Dungeon entrance'),('bench53/chest','Chest'),('bench53/gold','Gold')]):
 place(key,caption,12+488*(i%3),536+166*(i//3),480,60)
out.save('R53-Panel.png')
