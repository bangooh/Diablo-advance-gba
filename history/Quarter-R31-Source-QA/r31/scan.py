from strict import *
from PIL import Image,ImageDraw
from scipy import ndimage as nd
pal=np.array([[(int(v)>>s&31)*255//31 for s in (0,5,10)]for v in np.fromfile('palette.bin','<u2')],np.uint8)
def blocks(b):
 seen=set()
 for t,i,a,l,r,p in frames(b):
  if a in seen:continue
  seen.add(a)
  if blue[p].any():yield t,i,a,l,r,p
def groups(p):
 q=p!=255
 labels,n=nd.label(q,np.ones((3,3)))
 v=np.bincount(labels.ravel())
 valid=np.bincount(labels.ravel(),weights=blue[p].ravel())==v
 return blue[p]&valid[labels],v[labels]
def grid(rows,name,cols=6):
 out=Image.new('RGB',(cols*152,((len(rows)+cols-1)//cols)*120))
 for j,(k,p,m) in enumerate(rows):
  v=pal[p];v[p==255]=[28,19,14];v[m]=[0,210,255]
  im=Image.fromarray(v);im=im.resize((im.width*2,im.height*2),0);im.thumbnail((150,104),0)
  x,y=j%cols*152,j//cols*120;out.paste(im,(x,y));ImageDraw.Draw(out).text((x,y+103),k)
 out.save(name+'.png')
if __name__=='__main__':
 c=collections.Counter();rows=[]
 for t,i,a,l,r,p in blocks(d):
  g,v=groups(p)
  if g.any():
   m=mask(p);s=strict(p)
   c['all']+=int(g.sum());c['iso']+=int((g&(v==1)).sum());c['masked']+=int((m&g).sum());c['strict']+=int(s.sum());c['fmt',d[a]]+=1
   rows.append((('m'if t==0xb89e4 else 'p')+str(i)+' '+str(g.sum()),p,g))
 print(c,len(rows))
 rows.sort(key=lambda x:-int(x[-1].sum()));grid(rows[:30],'group');grid(rows[::max(1,len(rows)//30)][:30],'single')
