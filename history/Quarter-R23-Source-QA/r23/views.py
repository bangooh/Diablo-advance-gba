from assets import *
from stable_kd import cKDTree
from math import pi
v=np.fromfile('r23/palette.bin','<u2')
pal=np.array([[(int(k)>>s&31)*255//31 for s in (0,5,10)] for k in v],np.uint8)
tree=cKDTree(pal[:168])
si,co=np.sin,np.cos
def model(t):
 img=extract(t)[80:390,90:455].astype(float)
 pts=[]
 def dot(x,z,y,val):
  x,z,y,val=np.broadcast_arrays(x,z,y,val)
  pts.append(np.stack([x,z,y,val],-1).reshape(-1,4))
 u,v=np.mgrid[0:1:240j,0:1:140j]
 a=u*2*pi
 def slab(rx,rz):
  dot(rx*si(a)*v,rz*co(a)*v,0,np.where(v>.88,42+14*co(a*16),8))
 if t==2:
  slab(18,17)
  for j in range(14):
   q=(u+j)*.418-2.9;r=8+9*v
   dot(si(q)*r,co(q)*r,1+j*.69,32+j*4+38*(u<.09)-15*(v>.94))
  p=img[(96+49*v).astype(int),(144+39*(u*4%1)).astype(int)].mean(2)
  r=8.5+.65*(v<.09)+.85*(v>.88)
  dot(r*si(a),r*co(a),32*v,(p*.72+20)*np.where((v*7)%1<.12,.55,1)+18*(v>.96))
  dot(9.4*v*si(a),9.4*v*co(a),32,60+p*.38+17*(v>.9))
 elif t==3:
  slab(21,13)
  p=img[(83+34*v-14*u).astype(int),(57+28*u).astype(int)].mean(2)
  q=u*pi
  for i in range(5):
   r=1-.11*i
   x=19*r*co(q);y=24*r*si(q)
   n=1.5*si(31*q+v*3)+co(17*q-3*v)
   dot(x*(1+.04*n),v*18-10,y+n*r*.72,(p*.75+13+n*6)*(1-i*.16))
   dot(x*(1-v*.115),8-i*1.45+n*.44,y*(1-v*.115), (p*1.22+28+n*9)*(1-i*.20))
  dot(18*co(q)*v,-1,22*si(q)*v,5)
  for j in range(6):dot((u-.5)*19,1+j*1.8+v*1.8,.2+j*.18,11+j*6+15*(v>.8))
 else:
  slab(19,18)
  p=img[(132+27*v).astype(int),(113+16*u).astype(int)].mean(2)
  for j in range(6):
   b=j/5;r=14+4*si(b*pi);q=u*pi
   radius=1.96+.45*co(6*q)
   g=v*2*pi
   x=(r+radius*co(g))*co(q);z=-14+28*b+radius*si(g)-3*si(q)
   y=(21+4*si(pi*b)+radius*co(g))*si(q)
   dot(x,z,y,(p*.24+55+47*co(g-.6)+9*si(q*15+b*4))*(.7+.36*si(q)))
  dot(14*v*co(u*pi),-13,19*si(u*pi)*v,9)
  for j in range(9):
   q=pi*(j+u)/9
   dot(14*co(q)*(1-v*.48),14+2*si(v*pi),si(q)*v*8,38+52*si(u*pi))
 return np.vstack(pts)
def make(t):
 x,z,y,p=model(t).T
 for i in range(8):
  a=i*pi/4;c,s=co(a),si(a)
  d=z*c-x*s
  X=np.rint(40+(x*c+z*s)*.96).astype(int);Y=np.rint(50+(.36*d-y)*.96).astype(int)
  k=Y*80+X
  depth=np.full(6400,-1e4);np.maximum.at(depth,k,d)
  # Resolve symmetric samples on the central axis within 1e-15 world units.
  mask=d==depth[k]
  if t==4 and i==4:mask|=(X==40)&(d>=np.nextafter(depth[k],-np.inf))&(np.abs(d-depth[k])<=1e-15)
  lum=np.full(6400,-1.)
  lum[k[mask]]=p[mask]*np.clip(.87+.011*d[mask]-.005*(X[mask]-40),.4,1.23)
  lum=lum.reshape(80,80)
  color=lum[:,:,None]*np.array([[1,.96,.9],[1,.89,.76],[1.1,.98,.82]][t-2])
  px=tree.query(color)[1].astype('u1');px[lum<0]=255
  yy,xx=np.where(px!=255);px=px[yy.min():yy.max()+1,xx.min():xx.max()+1]
  yield px,40-xx.min(),50-yy.min()-3
