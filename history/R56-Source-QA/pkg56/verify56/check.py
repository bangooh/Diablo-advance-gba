from pathlib import Path
from PIL import Image
import subprocess as sp
args=['./sim','QR56Info.gba','-town52','35']
shots={'normal':3}
def key(k,name=None):
 args.extend([f'12:{k:x}','25'])
 if name:shots[name]=len(args)-1
key(8,'start')
for k in [64,128,1,128,128,128,128,16,128]:key(k)
key(16,'changed')
key(128);key(1,'menu')
key(2);key(2,'back');key(8);key(4,'quick')
p=sp.run(args,check=True,capture_output=True);Path('keys.log').write_bytes(p.stderr)
out=Image.new('RGB',(480,480))
for j,(n,i) in enumerate(shots.items()):
 im=Image.frombytes('RGBA',(240,160),Path(f'shots/{i:02}.rgb').read_bytes()).convert('RGB')
 im.save(n+'.png')
 out.paste(im,((j%2)*240,(j//2)*160))
out.save('menus.png')
print(Path('ew').read_bytes()[0x3fb80:0x3fb84].hex())
