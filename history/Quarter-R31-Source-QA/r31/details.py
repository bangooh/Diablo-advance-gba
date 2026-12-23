from scan import *
c=collections.Counter();rows=[];alt=[];by=collections.Counter()
for t,i,a,l,r,p in frames(d):
 kind='m'if t==0xb89e4 else'p'
 m=np.isin(p,[165,166,191,222,223,224])
 if m.any():by[kind+str(i//100)]+=int(m.sum());alt.append((kind+str(i),p,m))
 if not blue[p].any():continue
 g,v=groups(p)
 if not g.any():continue
 c[kind+str(i//100)]+=int((g&(v==1)).sum())
 if kind=='m' or i<2240 or 2400<=i<2760 or 2880<=i<3300 or 3540<=i<3900:rows.append((kind+str(i),p,g))
print(c,by,len(rows))
if alt:grid(alt[::max(1,len(alt)//30)][:30],'sat')
grid(rows[::max(1,len(rows)//42)][:42],'normal')
