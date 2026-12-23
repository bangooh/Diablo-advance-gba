from pathlib import Path as P
from PIL import Image
import subprocess as sp,re
meta=[list(map(int,re.findall('[0-9]+',x))) for x in P('../r53/meta.h').read_text().splitlines()[1:-1]]
def run(t,count,rom='QR53Info',name='',hp=4):
 k=0x30072c0+4*meta[t][0]
 args=f'./sim {rom}.gba -prop w2028a4c=60 b20375c0=0 b20376f4=1 20 w2028a54=980 w2028a58=2c80 w2028a5c=980 w2028a60=2c80 w2028a64=980 w2028a68=2c80 w2028a6c={hp:x} w2028a6e=6 b2028a70={t:x} w2028a74=80 w{k:x}={count:x} 12 24 10 12'.split()
 s=sp.run(args,capture_output=True,check=True)
 P(name+'.log').write_bytes(s.stderr)
 im=Image.frombytes('RGBA',(240,160),P('shots/21.rgb').read_bytes()).convert('RGB')
 im.save(name+'.png')
 return im
if __name__=='__main__':
 out=Image.new('RGB',(480,200))
 for i,(t,n) in enumerate([(30,0),(30,14),(30,15),(30,30),(22,30),(54,0),(55,0),(90,30)]):
  im=run(t,n,name=f'a{i}');out.paste(im.crop((0,110,240,160)),(240*(i%2),50*(i//2)))
 out.resize((960,400),0).save('qa.png')
