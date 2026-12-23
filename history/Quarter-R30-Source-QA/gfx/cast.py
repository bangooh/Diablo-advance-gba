from pad import *
ids=[[0,1,30,31,2,34,20],[32,6,33,3,7,4,8],[10,11,29,12,15,14,13],[18,21,23,24,36,35]]
page=int(sys.argv[1]);begin('fx28'+str(page),'gfx/void%d.sav'%page)
for j,spell in enumerate(ids[page]):
 if not spell:continue
 core.loadstate(('tests/magic26%d/s.30'%page).encode())
 seq('65 '+'24:80 40 '*j+' 28:1 65 14:2 60 18:2 80')
 for ii in range(1,37):core.putb(0x3a0d0+ii,1)
 core.poke(0x39f80,0x5000);core.poke(0x28a48,30)
 x,y=rd(0x25f98),rd(0x25f94)
 for a in (0x28a54,0x28a64):core.poke(a,x);core.poke(a+4,y+512)
 core.poke(0x28a6c,0x40004000);core.putb(0x28a70,30)
 sounds=set(); original=press if "original" not in globals() else original
 def press(n,k=0):
  for _ in range(n):
   original(1,k);sounds.add((rd(0x3fe94),word(0x25f68)))
 press(10);out=Image.new('RGB',(960,320))
 for i,t in enumerate([0,16,14,14,16,32,90,240]):
  press(t,2 if i==1 else 0);im=pic('frame');out.paste(im,(i%4*240,i//4*160))
 out.save('gfx/spell%d.png'%spell)
 print(spell,rd(0x25f70),rd(0x39f80),word(0x28a6c),sorted(sounds))
core.stop()
