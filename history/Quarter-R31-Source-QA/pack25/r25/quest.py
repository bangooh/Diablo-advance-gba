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
if __name__=='__main__':
 jobs=[('town',None,Path('r32/start').read_text()+' 140'),('enter',15,'b2026613=2 b2026623=2 '+tp(57,13)+a+'ready 140'),('quick',5,'50 12:4 100'),('menu',5,'50 12:8 100')]+[('up'+str(i),i,'up '+a+'ready 120') for i in (5,9,13)]+[(n,i,tp(x,y)+a+'ready 100')for n,i,x,y in [('staff',15,24,40),('blood',5,63,56),('blind',7,55,57),('mush',9,10,11),('steel',13,14,53),('bone',6,8,8),('bones',6,30,69),('banner',4,38,31)]]
 pool(check,jobs)
 scene([x[0]for x in jobs]+['end'])
