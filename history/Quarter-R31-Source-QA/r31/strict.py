from cleanup import *
def strict(p):
 if not blue[p].any():return blue[p]
 h,w=p.shape
 v=np.pad((p==255).astype('u1'),2,constant_values=0)
 return blue[p]&(sum(v[j:j+h,k:k+w]for j in range(5)for k in range(5))==24)
if __name__=='__main__':
 seen=set(); count=collections.Counter()
 for t,i,a,l,r,p in frames(d):
  if a in seen:continue
  seen.add(a)
  m=strict(p)
  if m.any():count.update(map(int,p[m]))
 print(count)
