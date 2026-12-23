from cleanup import *
import csv
seen=set();count=collections.Counter()
with open('blue.csv','w')as out:
 w=csv.writer(out);w.writerow(['type','first_frame','offset','candidates','isolated'])
 for t,i,a,l,r,p in frames(d):
  if a in seen:continue
  seen.add(a);m=mask(p)
  if not m.any():continue
  h,z=p.shape
  v=np.pad((p==255).astype('u1'),1,constant_values=1)
  n=sum(v[j:j+h,k:k+z]for j in range(3)for k in range(3))
  kind='monster' if t==0xb89e4 else 'player'
  w.writerow([kind,i,hex(a),int(m.sum()),int((m&(n==8)).sum())])
  count[kind]+=int(m.sum());count['isolated']+=int((m&(n==8)).sum())
print(count)
assert len(set(d[j:j+16]for j in range(0x1f6148+192*16,0x1f6148+224*16,16)))==1
