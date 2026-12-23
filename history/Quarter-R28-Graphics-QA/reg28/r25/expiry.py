from check import *
a=read('down25','before');x,y=w(a,0x25f98),w(a,0x25f94)
n='expiry25'
run(n,1,'clear down 20 '+fake(0,x,y,1200)+fake(1,x+128,y,1200,k=96)+' @start 3480 @near '+' '.join('3 @p%d'%j for j in range(90)))
start=w(read(n,'start'),0x2970c);seen=set()
for j in ['near']+['p%d'%k for k in range(90)]:
 b=read(n,j);t=(w(b,0x2970c)-start)%65536;seen.add(t)
 assert w(b,mob(0)+18)==max(1200-t,0) and b[mob(0)+38]==(2 if t<1200 else 0),t
 assert b[mob(1)+38]==2 and w(b,mob(1)+18)==1200
print(min(seen),max(seen),sorted(seen&{1199,1200,1201}))
