from cleanup import *
from PIL import Image
v=np.fromfile('../r23/palette.bin','<u2');pal=np.array([[(int(k)>>s&31)*255//31 for s in (0,5,10)]for k in v],np.uint8)
seen=set();c=collections.Counter();rows=[]
for t,i,a,l,r,p in frames(d):
 if a in seen:continue
 seen.add(a)
 if not blue[p].any():continue
 h,w=p.shape
 v=np.pad((p==255).astype('u1'),1,constant_values=0)
 n=sum(v[j:j+h,k:k+w]for j in range(3)for k in range(3))
 for y,x in zip(*np.where(blue[p]&(n==8))):
  c[int(p[y,x])]+=1
  im=pal[p];im[p==255]=[55,40,40]
  rows.append(np.pad(im,((10,10),(10,10),(0,0)))[y:y+21,x:x+21])
print(len(rows),c,[(k,pal[k].tolist()) for k in c])
img=Image.new('RGB',(320,240))
for j,r in enumerate(rows[:48]):img.paste(Image.fromarray(r).resize((40,40),0),(j%8*40,j//8*40))
img.save('samples.png')
