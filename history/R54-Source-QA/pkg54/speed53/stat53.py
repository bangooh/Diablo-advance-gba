import math
def report(tag,l,key):
 w=[x for x in l if x[0]==key]
 a=w[0];z=w[-1];dt=(len(w)-1)/59.7275
 dx=(z[5]-a[5])/65536;dy=(z[6]-a[6])/65536
 move=[(p,q)for p,q in zip(w,w[1:]) if q[2]!=p[2]]
 stalls=sum(q[5:7]==p[5:7] for p,q in move)
 print(tag, 'fps %.1f speed %.3f xy %.2f %.2f stalls %s hp%d'%( (z[2]-a[2])/dt,math.hypot(dx,dy)/dt,dx,dy,stalls,z[7]),flush=True)
