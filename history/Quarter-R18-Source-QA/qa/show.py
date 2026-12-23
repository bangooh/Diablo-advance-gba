from scenes import *
from PIL import ImageDraw,ImageFont
def grab(t):
 j,x,y,h=t
 return go('review'+str(j),Path('lake/s' if j%2==0 else 'fight0/done').resolve(),x,y,h,'60 @f')
with cf.ThreadPoolExecutor(4) as pool:
 list(pool.map(grab,[(2*i+k,*v) for i,v in enumerate([(22,9,0),(17,11,64),(22,14,128),(24,10,0),(24,9,0)]) for k in range(2)]))
board=Image.new('RGB',(1490,820),'#16181a')
d=ImageDraw.Draw(board)
for i,(name,label) in enumerate([('lava','10층   ·   용암 지대'),('lava2','10층   ·   용암 사이 통로'),('review0','오염된 수원   ·   정화 전'),('review1','오염된 수원   ·   마지막 몬스터 처치 후')]):
 x=18+i%2*734;y=15+i//2*402
 d.text((x,y),label,font=ImageFont.truetype('/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc',27,index=1),fill='#ebcc92',anchor='lt')
 board.paste(Image.open(name+'.png').crop((0,0,240,112)).resize((720,336),0),(x,y+45))
board.save('R18-Lava-Water.png')
