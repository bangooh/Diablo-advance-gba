from props import *
def crop(k,p,idx):
 im=Image.fromarray(pal[p]);v=np.asarray(im).copy();v[p==255]=[53,35,26]
 im=Image.fromarray(v);im.resize((im.width*5,im.height*5),0).save(k+'.png')
 print(k,idx,p.shape,'single',np.argwhere(groups(p)[0]&(groups(p)[1]==1)).tolist()[:8])
for t,i,a,l,r,p in frames(d):
 if (t==0xb89e4 and i in (3391,3396,3401,3406,3409,474,499,2268,14188)) or (t!=0xb89e4 and i in (1795,2154,2348)):crop(str(i)+('m' if t==0xb89e4 else 'p'),p,(hex(a),l,d[a]))
for t,i,a,p in raw(d):
 if t==0x1d0630:crop('well'+str(i),p,hex(a))
