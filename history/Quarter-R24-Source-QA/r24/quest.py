from lab import *
reset=' b2026613=1 b2026623=0 b202661f=0 b202661b=0 '
a=' 40 16:1 90 '
def check(z):
 n,i,c=z
 b=run(n,i,('clear '+reset if i else '')+c+' +s')
 print(n,b[0x25fac],b[0x29a98],b[0x26604:0x26624].hex(),b[0x297a0:0x297ac].hex())
def scene(names,out='view',cols=4):
 im=Image.new('RGB',(240*cols,160*((len(names)+cols-1)//cols)))
 for j,n in enumerate(names):
  p=Path('tests')/(n+'.png' if '/' in n else n+'/end.png')
  if p.exists():im.paste(Image.open(p),(j%cols*240,j//cols*160))
 im.save(out+'.png')
