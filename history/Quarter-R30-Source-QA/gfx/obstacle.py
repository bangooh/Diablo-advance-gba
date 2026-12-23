from pad import *
begin('obstacle','gfx/nosave.sav')
for page,j,spell in [(0,1,1),(0,2,30),(1,3,3),(2,5,14),(3,5,35)]:
 core.loadstate(('tests/magic26%d/s.30'%page).encode());seq('65 '+'24:80 40 '*j+' 28:1 65 14:2 60 18:2 80')
 core.poke(0x39f80,0x5000);core.poke(0x28a48,0x7000)
 x,y=rd(0x25f98),rd(0x25f94)
 for a in (0x28a54,0x28a64):core.poke(a,x);core.poke(a+4,y+768)
 core.poke(0x28a6c,0x40004000);core.putb(0x28a70,30)
 cell=0x20455+(y//256+1)*80+x//256
 core.snap();out=Image.new('RGB',(960,320))
 for row in [0,1]:
  core.restore()
  for z in range(4):
   for offset in [-1,0,1]:core.putb(cell+(z-1)*80+offset,0 if z==1 and row else 1)
  core.putb(0x376f4,1)
  for i,t in enumerate([32,20,22,90]):
   press(t,2 if i==1 else 0);out.paste(pic('o'),(i*240,row*160))
  print(spell,row,byte(cell),rd(0x39f80),word(0x28a6c),pos())
 out.save('gfx/block%d.png'%spell)
core.stop()
