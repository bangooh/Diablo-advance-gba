from assets import *
from scipy.ndimage import map_coordinates
from scipy.spatial import cKDTree
import math
def make():
 rgb=extract(1)[80:390,90:455].astype(float)
 v=np.fromfile('r22/palette.bin','<u2')
 pal=np.array([[(int(k)>>s&31)*255//31 for s in (0,5,10)] for k in v[:168]])
 tree=cKDTree(pal)
 for j in range(8):
  a=j*math.pi/4;c,s=math.cos(a),math.sin(a)
  Y,X=np.indices((80,96));X=(X-48)/.94;Y=(48-Y)/.94
  D=np.full(X.shape,-1000.);out=np.full(X.shape,255,'u1')
  def box(x0,x1,z0,z1,y0,y1,kind=0,shade=1):
   for ax,b,lo,hi in [(0,x1 if -s>0 else x0,z0,z1),(1,z1 if c>0 else z0,x0,x1),(2,y1,x0,x1)]:
    if ax==0:
     if abs(s)<.01:continue
     u=(X-c*b)/s;d=-b*s+u*c;w=Y+.34*d;light=.90
    if ax==1:
     if abs(c)<.01:continue
     u=(X-s*b)/c;d=-u*s+b*c;w=Y+.34*d;light=1
    if ax==2:
     d=(b-Y)/.34;u=c*X-s*d;w=s*X+c*d;light=1.16
    mask=(d>D)&(u>=lo-.001)&(u<=hi+.001)&(w>=(z0 if ax==2 else y0)-.001)&(w<=(z1 if ax==2 else y1)+.001)
    if not mask.any():continue
    D[mask]=d[mask]
    t=(u[mask]-lo)/(hi-lo);h=w[mask]
    if ax==2:
     p=(h-z0)/(z1-z0)
     xx=222+t*71-p*11;yy=94+t*35+p*5
     edge=np.minimum.reduce([h-z0,z1-h,u[mask]-lo,hi-u[mask]])
     light*=np.where(edge<.85,1.25,1)
    elif kind==1:
     xx=151+t*14;yy=134+t*7+(y1-h)/(y1-y0)*44
    else:
     xx=165+61*t;yy=142-30.5*t+(y1-h)/(y1-y0)*42
     light*=np.where((h%5)<1,.59,1.)
     light*=np.where(((u[mask]+(h//5%2)*6)%13)<1,.78,1)
     light*=np.where(h<4,.66,1)
    if kind==2 and ax==1 and c>0:light*=.14+.38*(h/24)**2
    if kind==3:
     xx=175+t*30;yy=176-t*15
     light=1.4 if ax==2 else .18
    color=np.stack([map_coordinates(ch,[yy,xx],order=1)for ch in rgb.transpose(2,0,1)],1)
    if kind==3 and ax==2:
     color=color*.16+np.array([.94,.99,1.1])*((43+29*np.cos((h+15)*.88))*(.85+h*.018))[:,None]
    out[mask]=tree.query(color*(shade*light if np.isscalar(light) else (shade*light)[:,None]))[1]
  box(-29,29,-23,-16,0,24,2,shade=.8)
  box(-30,30,-24,-15,24,27,shade=1.07)
  box(-21,21,-15,22,0,.1,shade=.10)
  box(-21,21,-15,22,0,.3,3,shade=.78)
  for x in [-25,25]:
   box(x-4,x+4,-17,21,0,24,shade=.94)
   box(x-5,x+5,-23,23,24,27)
   box(x-5,x+5,16,22,0,24,1,1.14)
   box(x-6,x+6,15,23,0,3,shade=.87)
   box(x-6,x+6,15,23,22,25,shade=.96)
  y,x=np.where(out!=255);p=out[y.min():y.max()+1,x.min():x.max()+1]
  print(j,p.shape,p.size)
  yield p,48-x.min(),48-y.min()-5
if __name__=='__main__':
 frames=list(make());print(sum(a.size for a,x,y in frames))
