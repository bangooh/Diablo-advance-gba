from pathlib import Path
import subprocess as sp
from PIL import Image
def run(scene,*args):
 sp.run(['./sim','QR57Info.gba','-'+scene,'30',*args],check=True,capture_output=True)
 return Path('ew').read_bytes()
def keys(*ks):
 return [s for k in ks for s in (f'14:{k:x}','24')]
def shot(i):
 return Image.frombytes('RGBA',(240,160),Path(f'shots/{i:02}.rgb').read_bytes()).convert('RGB')
def check(name,test):
 assert test,name
 print('PASS',name)
def mode(b):return b[0x25f70],b[0x25f74]
for scene in ('town52','prop'):
 for c in range(3):
  b=run(scene,f'w2028a2c={c}','65:4','30','@opened',*keys(4))
  a=Path('opened').read_bytes()
  check(f'{scene} class {c} hold SELECT then toggle', mode(a)==(0,1) and mode(b)==(0,0) and a[0x28a2c]==b[0x28a2c]==c)
b=run('town52',*keys(4,2,8,64,128,1,128,128,128,128,16,128,1,2,2))
check('options 40%, previous menu, return',b[0x3fb80]==0x44 and mode(b)==(0,0))
out=Image.new('RGB',(480,320))
for j,i in enumerate([7,5,25,33]):out.paste(shot(i),(j%2*240,j//2*160))
out.resize((1440,960),Image.Resampling.NEAREST).save('../R57-Controls.png')
b=run('town52',*keys(8,4,2))
check('START SELECT B returns to shortcuts',mode(b)==(1,0))
for h,m,v,expected in [(22,193,3,[1,2]),(21,193,3,[0,2]),(22,192,3,[1,0]),(20,180,0,[1,2]),(28,300,4,[0,2]),(40,256,4,[1,0])]:
 b=run('prop',f'w2028a48={h:x}',f'w2039f80={m:x}','b203a0b3=1','b203a0b4=2',f'b203fb80={v*17:x}','w203fb84=0','12')
 check(f'HP {h} MP {m} threshold {v*10}% belt {expected}',list(b[0x3a0b3:0x3a0b5])==expected)
for f,v in [('fresh',0x33),('loaded',0x44),('oldfresh',0x23),('converted',0x55)]:
 check(f+' '+hex(v),Path(f).read_bytes()[0x3fb80]==v)
