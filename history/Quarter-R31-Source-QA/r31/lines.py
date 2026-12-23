from props import *
def lines(p):
 a=blue[p]
 h,w=p.shape
 v=np.pad(np.isin(p,[0,254,255]),1,constant_values=True)
 res=np.zeros_like(a)
 for j,k in [(0,1),(1,0),(1,1),(1,-1)]:
  line=a&v[1-j:1-j+h,1-k:1-k+w]&v[1+j:1+j+h,1+k:1+k+w]
  ref=np.zeros((3,3),bool);ref[1,1]=ref[1+k,1-j]=ref[1-k,1+j]=True
  label,n=nd.label(line,ref)
  res|=line&(np.bincount(label.ravel())[label]>=3)
 return res
if __name__=='__main__':
 rows=[];c=collections.Counter()
 for t,i,a,l,r,p in blocks(d):
  z=lines(p)
  if z.any():
   k='m' if t==0xb89e4 else 'p';rows.append((k+str(i)+' '+str(z.sum()),p,z));c[k+str(i//100)]+=int(z.sum())
 for t,i,a,p in raw(d):
  z=lines(p)
  if z.any():rows.append(('obj'+hex(t)+' '+str(i),p,z))
 print(c,len(rows))
 if rows: grid(rows[::max(1,len(rows)//30)][:30],'line')
