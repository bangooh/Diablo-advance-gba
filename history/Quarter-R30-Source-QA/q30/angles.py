from lab import *
import csv
def shot(r):
 n=r['name'];s='tests/route29'+n+'_'+r['direction']+'/s'
 p=Path('tests')/('view29'+n)
 b=run('view29'+n,s,''.join(f'w2028a4c={a*32:x} b20376f4=1 35 @a{a} 'for a in range(8)))
 pic=Image.new('RGB',(960,320));xy=[]
 for a in range(8):
  z=(p/('a'+str(a))).read_bytes()
  assert z[0x28a4c]==a*32,(n,a)
  xy.append(z[0x25f94:0x25f9c])
  pic.paste(Image.open(p/(str(a)+'.png')),(a%4*240,a//4*160))
 assert len(set(xy))==1,n
 pic.save('q30/gallery/'+n+'.png')
 return n
Path('q30/gallery').mkdir(exist_ok=True)
rows=list(csv.DictReader(open('q30/routes.csv')))
print(pool(shot,[r for r in rows if r['pass']=='1']))
