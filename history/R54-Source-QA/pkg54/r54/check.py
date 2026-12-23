from pathlib import Path as P
from PIL import Image
import subprocess as sp
def sim(s,k):
 args=['./sim','QR54Info.gba',*s.split()]
 r=sp.run(args,check=True,capture_output=True)
 P(k+'.log').write_bytes(r.stderr)
 i=max(i for i,x in enumerate(args) if x[0].isnumeric())
 im=Image.frombytes('RGBA',(240,160),P(f'shots/{i:02}.rgb').read_bytes()).convert('RGB')
 im.save(k+'.png')
 print(k,r.stderr.decode().splitlines()[-3],flush=True)
def place(x,z):
 return f' w2025f98={x:x} w2025f94={z:x} w2032342={x>>8:x} w2032340={(x&255)<<8:x} w2032346={z>>8:x} w2032344={(z&255)<<8:x} '
sim(P('scene').read_text().split('.gba ')[1].split('w2025f98')[0]+' +town52','start')
sim('-town52 '+place(54*256-120,16*256+128)+' 30','cain')
sim('-town52 '+place(17*256+128,58*256+128)+' 20','entrance')
for k,a in [('idle','b20375c0=0'),('down','down'),('up','up'),('chest','w20375cc=2d90 b20376f4=1'),('gold','w2039fb0=980 w2039fb2=2e20 w2039fb4=2a b2039fb6=1 w203a0c0=1'),('taken','w2039fb0=980 w2039fb2=2e20 w2039fb4=2a b2039fb6=1 w203a0c0=1 16 12:1'),('menu','14:8'),('back','14:8 30 12:2')]:
 sim('-prop '+a+' 18',k)
out=Image.new('RGB',(480,6*56))
for j,k in enumerate('start cain entrance idle down up chest gold taken menu back'.split()):
 out.paste(Image.open(k+'.png').crop((0,104,240,160)),(240*(j%2),56*(j//2)))
out.resize((960,672),0).save('grid.png')
