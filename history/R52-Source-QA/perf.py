import subprocess as sp, re,struct,pathlib
from PIL import Image,ImageDraw
D=pathlib.Path
out=Image.new('RGB',(960,3*240),'#100e10')
dr=ImageDraw.Draw(out)
for j,r in enumerate(__import__('sys').argv[1:]):
 scene=D('scene').read_text().replace('QR49RED6',r)
 sp.run(['bash','-c',scene],check=True)
 for row,typ in enumerate([6,22,30,54,92,14,26,40]):
  args=['./prof',r+'.gba','-prop','w2028a4c=60','b20375c0=0','b20376f4=1','20']
  def add(a,v):
   args.extend([f'w{a:x}={v&65535:x}',f'w{a+2:x}={v>>16:x}'])
  def enemy(k,x,y):
   a=0x2028a54+k*40
   for u in [0,8,16]:add(a+u,x);add(a+4+u,y)
   add(a+24,0x40004000);add(a+28,typ);add(a+32,128);add(a+36,0)
  enemy(0,0x980,0x2c80)
  args+=['12','24','30']
  i=len(args)-2
  for k,(x,y) in enumerate([(150,-160),(0,-220),(180,50),(-160,110),(-160,-90)]):enemy(k,0x980+x,0x2e80+y)
  args+=['20','360']
  s=sp.run(args,stdout=sp.DEVNULL,stderr=sp.PIPE,check=True).stderr.decode()
  D(f'{r}-{typ}.log').write_text(s)
  times=[int(x)for x in re.findall(r' f(\d+) m',s)]
  print(r,typ,round((times[-1]-times[-2])*59.7275/360,1), [l for l in s.splitlines() if l.startswith('hit')][-2:], flush=True)
  D(f'{r}-{typ}.rgb').write_bytes(D(f'shots/{i:02}.rgb').read_bytes())
  if row>2:continue
  im=Image.frombytes('RGBA',(240,160),D(f'shots/{i:02}.rgb').read_bytes()).convert('RGB')
  out.paste(im.crop((120,12,240,82)).resize((480,210),0),(480*j,240*row+24))
  dr.text((480*j+10,240*row+3),r+'   /   ID '+str(typ),fill='#ffda88')

