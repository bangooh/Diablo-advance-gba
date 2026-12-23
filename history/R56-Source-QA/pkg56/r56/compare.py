from PIL import Image,ImageDraw,ImageFont
out=Image.new('RGB',(992,992),'#171411')
d=ImageDraw.Draw(out);f=ImageFont.truetype('/usr/share/fonts/truetype/artifacts/inter/Inter_700Bold.ttf',21)
for j,(k,txt) in enumerate([('before','R55'),('03','R56'),('back','Options   /   HP 40%    MP 30%'),('05','Options   /   HP OFF    MP 80%')]):
 y=8+j*246;d.text((16,y),txt,font=f,fill='#dec284')
 im=Image.open('verify56/'+k+'.png')
 out.paste(im.crop((0,107,240,160)).resize((960,212),0),(16,y+29))
out.save('R56-HUD.png')
