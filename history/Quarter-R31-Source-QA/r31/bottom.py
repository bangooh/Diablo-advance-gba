from scan import *
c=collections.Counter();rows=[]
for t,i,a,l,r,p in blocks(d):
 g,v=groups(p)
 m=(g&(v==1));z=np.zeros_like(m);z[-max(2,p.shape[0]//6):]=True
 k='m'if t==0xb89e4 else 'p'
 if strict(p).any():print(k+str(i),d[a],np.argwhere(strict(p)).tolist())
 if not (m&z).any():continue
 c[k+str(i//100)]+=int((m&z).sum())
 if 3384<=i<=3415 and k=='m' and i!=3409:continue
 rows.append((k+str(i),p,m&z))
print(c,len(rows));grid(rows[:36],'bot')
