from scan import *
def raw(b):
 for t,base,n in [(0x1c7df4,0x1c7ecc,18),(0x1e011c,0x1e01f4,18),(0x206d98,0x1d58dd,14),(0x1d0630,0x1d0660,4)]:
  for i in range(n):
   if n==14:o,_,w,h=struct.unpack_from('<IHBB',b,t+12*i)
   else:o,w,h=struct.unpack_from('<IHH',b,t+12*i)
   p=np.frombuffer(b,np.uint8,w*h,base+o).reshape(h,w)
   yield t,i,base+o,p
if __name__=='__main__':
 rows=[]
 for t,i,a,p in raw(d):
  g,v=groups(p);m=mask(p)
  if m.any()or g.any():rows.append((hex(t)+' '+str(i)+' '+str(m.sum()),p,g|m))
 print(len(rows))
 if rows:grid(rows,'objects')
