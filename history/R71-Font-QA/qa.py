from pathlib import Path as P
from PIL import Image,ImageChops
import subprocess as sp
import test
def sim(s,k):
 args=['./sim',rom+'.gba',*s.split()]
 r=sp.run(args,check=True,capture_output=True)
 i=max(i for i,x in enumerate(args) if x[0].isnumeric())
 im=Image.frombytes('RGBA',(240,160),P(f'shots/{i:02}.rgb').read_bytes()).convert('RGB')
 im.save(ver+k+'.png')
def place(x,z):
 return f' w2025f98={x:x} w2025f94={z:x} w2032342={x>>8:x} w2032340={(x&255)<<8:x} w2032346={z>>8:x} w2032344={(z&255)<<8:x} '
items=['start','cain','entrance','idle','down','up','chest','gold','taken','menu','back']
cases=[(30,0),(30,14),(30,15),(30,30),(22,30),(54,0),(55,0),(90,30),(0,17),(96,0)]
for ver,rom in [('70','QR70Motion'),('71','QR71Font')]:
 args=P('scene').read_text().split('.gba ')[1].split(' >')[0]
 if not P('prop').exists():sim(args,'prop')
 sim(args.split('w2025f98')[0]+' +town52','start')
 sim('-town52 '+place(54*256-120,16*256+128)+' 30','cain')
 sim('-town52 '+place(17*256+128,58*256+128)+' 20','entrance')
 for k,a in [('idle','b20375c0=0'),('down','down'),('up','up'),('chest','w20375cc=2d90 b20376f4=1'),('gold','w2039fb0=980 w2039fb2=2e20 w2039fb4=2a b2039fb6=1 w203a0c0=1'),('taken','w2039fb0=980 w2039fb2=2e20 w2039fb4=2a b2039fb6=1 w203a0c0=1 16 12:1'),('menu','14:8'),('back','14:8 30 12:2')]:
  sim('-prop '+a+' 18',k)
 for t,n in cases:test.run(t,n,rom,ver+f'm{t}_{n}')
items+=[f'm{t}_{n}' for t,n in cases]
out=Image.new('RGB',(480,len(items)*34))
for j,k in enumerate(items):
 a,b=[Image.open(v+k+'.png') for v in ['70','71']]
 for i,im in enumerate([a,b]):out.paste(im.crop((0,126,240,160)),(i*240,j*34))
 print(k,ImageChops.difference(a,b).getbbox(),flush=True)
out.save('all.png')
