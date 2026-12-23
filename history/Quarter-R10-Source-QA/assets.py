from original import fetch,struct,Path
import numpy as np
def frames(k):
 data=fetch('objects\\'+k+'.cel')
 n=struct.unpack_from('<I',data)[0]
 offs=struct.unpack_from('<%dI'%(n+1),data,4)
 for l,r in zip(offs,offs[1:]):
  f=data[l:r];p=10;out=[]
  while p<len(f):
   v=f[p];p+=1
   if v>127:out.extend([0]*(256-v))
   else:out.extend(f[p:p+v]);p+=v
  w=256-f[10]
  a=np.array(out,dtype='u1').reshape(-1,w)[::-1]
  y,x=np.where(a!=0)
  yield a[y.min():y.max()+1,x.min():x.max()+1],w//2-x.min(),len(a)-y.min()
if __name__=='__main__':
 from PIL import Image
 pal=np.fromfile('../r9/l1.pal',np.uint8).reshape(-1,3)
 for k in 'lever book1 book2 bcase bshelf bkslbrnt armstand weapstnd pedistl rockstan'.split():
  print(k,end=' ')
  for j,(a,x,y) in enumerate(frames(k)):
   Image.fromarray(pal[a]).save(k+str(j)+'.png');print(a.shape,end='')
  print()
