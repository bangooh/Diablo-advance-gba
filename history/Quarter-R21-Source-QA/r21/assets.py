def block(code):
 typ=int(code)>>12;k=int(code)&4095
 l,r=struct.unpack_from('<II',raw,k*4);s=raw[l:r];p=0
 buf=np.zeros((32,32),np.uint8)
 if typ==0:return np.frombuffer(s,'u1').reshape(32,32)[::-1]
 for j in range(32):
  if typ==1:
   x=0
   while x<32:
    t=s[p];p+=1
    if t>127:x+=256-t
    else:buf[31-j,x:x+t]=list(s[p:p+t]);p+=t;x+=t
  else:
   n=2*j+2 if j<16 else (62-2*j if typ in(2,3)else 32)
   if n==0:continue
   x=32-n if typ in(2,4)else 0
   a=p+(x%4)
   buf[31-j,x:x+n]=list(s[a:a+n]);p+=(n+3)&~3
 return buf
from original import fetch
import struct
import numpy as np
from PIL import Image
from pathlib import Path
ids=[[[62,57,58],[61,59,60]],[[48,71],[50,78]],[[47],[46]],[[0,45,41],[44,43,40],[46,42,39]]]
def extract(i):
 global raw
 get=lambda k:fetch(f'levels\\l{i}data\\l{i}.'+k)
 rgb=get('pal') or fetch('levels\\l4data\\l4_1.pal') or fetch('levels\\l4data\\l4base.pal')
 if not rgb: print('fallback',i);rgb=fetch('levels\\l1data\\l1.pal')
 pal=np.frombuffer(rgb,'u1').reshape(256,3)
 tiles=np.frombuffer(get('til'),'<u2').reshape(-1,4)
 mini=np.frombuffer(get('min'),'<u2').reshape(-1,16 if i==4 else 10)
 raw=get('cel')
 out=np.zeros((430,520),np.uint8)
 for j,row in enumerate(ids[i-1]):
  for k,t in enumerate(row):
   if not t:continue
   for q,m in enumerate(tiles[t-1]):
    x=2*k+q%2;y=2*j+q//2
    for z,c in enumerate(mini[m]):
     if not c:continue
     u=224+(x-y)*32+(z%2)*32;v=180+(x+y)*16-32*(mini.shape[1]//2-1-z//2)
     b=block(c);r=out[v:v+32,u:u+32];r[b>0]=b[b>0]
 im=pal[out].copy();im[out==0]=0
 return im
if __name__=='__main__':
 for i in range(1,5):Image.fromarray(extract(i)).crop((90,80,455,390)).save(f'r21/{i}.png')
# Evaluate bilinear interpolation without fused multiply-add rounding.
def shear(im,k,dy):
 arr=np.asarray(im.convert('RGBa'))
 y,x=np.indices(arr.shape[:2])
 yy=(k*(x+.5)+(y+.5))+dy-.5
 iy=np.floor(yy).astype(int)
 w=(yy-iy)[:,:,None]
 u=arr[iy.clip(0,len(arr)-1),x].astype(float)
 v=arr[(iy+1).clip(0,len(arr)-1),x].astype(float)
 out=u+(v-u)*w
 out[(yy<-.5)|(yy>=len(arr)-.5)]=0
 return Image.frombytes('RGBa',im.size,out.astype('u1').tobytes()).convert('RGBA')

def images():
 from PIL import ImageDraw
 from stable_kd import cKDTree
 v=np.fromfile('r21/palette.bin','<u2')
 pal=np.array([[(int(k)>>s&31)*255//31 for s in (0,5,10)] for k in v[:168]])
 tree=cKDTree(pal)
 polys=[[(148,132),(229,87),(316,130),(311,142),(311,188),(234,230),(148,188)],[(135,84),(147,74),(173,71),(195,78),(199,90),(197,151),(219,154),(235,166),(235,184),(173,218),(106,194),(131,181)],[(40,80),(168,12),(178,75),(201,113),(100,169),(49,145)],[(48,156),(67,131),(101,111),(161,101),(208,111),(245,141),(253,176),(228,209),(167,242),(119,235),(68,209)]]
 for i,(poly,size) in enumerate(zip(polys,[(74,46),(74,51),(72,46),(76,48)])):
  rgb=extract(i+1)[80:390,90:455]
  mask=Image.new('L',(365,310));ImageDraw.Draw(mask).polygon(poly,fill=255)
  im=Image.fromarray(rgb);im.putalpha(mask)
  if i==0:im=front(rgb)
  if i==1:im=shear(im,-.12,19)
  if i==3:im=im.transform(im.size,Image.Transform.AFFINE,(1,0,0,-.16,1,24),Image.Resampling.BILINEAR)
  if i==2:im=cavemouth(rgb)
  im=im.crop(im.getbbox()).resize(size,Image.Resampling.LANCZOS)
  a=np.array(im)
  target=np.clip(a[:,:,:3].astype(float)*[1.25,1.42,1.55,1.24][i],0,255)
  t=tree.query(target)[1].astype('u1')
  # The first projection has quarter-step targets. Respect the search
  # order between separate leaves when the distance is exactly tied.
  if i==0:
   t=tree.tree.query(target)[1].astype('u1')
  t[a[:,:,3]<128]=255
  yield t
def ground_images():
 from stable_kd import cKDTree
 v=np.fromfile('r21/palette.bin','<u2')
 pal=np.array([[(int(k)>>s&31)*255//31 for s in (0,5,10)] for k in v[:168]])
 tree=cKDTree(pal)
 y,x=np.indices((80,32));k=np.minimum(x,31-x)
 a=extract(1)[80:390,90:455]
 color=a[157+y%18,90+x].mean(2)
 for f in [1,.53]:
  lum=np.clip(11+color*.51,12,48)
  lum*=np.where((y%26==0)|((x+(y//26)*5)%16==0),.67,1.)
  yield tree.query(lum[:,:,None]*np.array([1,.955,.94])*f)[1].astype('u1')
def front(rgb):
 # Reproject each plane of the original L1 stairwell to the lower view.
 from scipy.ndimage import map_coordinates
 rgba=np.zeros((92,148,4),'u1')
 def quad(target,orig,light=1):
  from PIL import ImageDraw
  mask=Image.new('1',(148,92));ImageDraw.Draw(mask).polygon(target,fill=1)
  y,x=np.where(np.array(mask))
  p=np.array(target,float);u,v=p.T
  mat=np.array([u,v,u*v,np.ones(4)]).T
  xy=np.array([x,y,x*y,np.ones(len(x))]).T@np.linalg.solve(mat,orig)
  for k in range(3):rgba[y,x,k]=np.clip(map_coordinates(rgb[:,:,k],xy[:,::-1].T,order=1)*light,0,255)
  rgba[y,x,3]=255
 quad([(23,14),(124,14),(124,65),(23,65)],[(232,102),(295,134),(295,179),(232,148)],.22)
 for mirror in (0,1):
  def side(q,v,l=1):quad([(147-x if mirror else x,y)for x,y in q],v,l)
  side([(8,29),(35,10),(35,63),(8,87)],[(161,141),(229,106),(230,150),(162,186)])
  side([(4,28),(31,4),(42,12),(23,35)],[(148,130),(220,92),(239,99),(168,139)],1.16)
  side([(4,29),(24,34),(24,89),(4,84)],[(149,131),(168,140),(168,190),(149,180)],1.3)
 quad([(30,4),(117,4),(108,14),(39,14)],[(225,91),(309,132),(296,139),(211,99)],1.15)
 for j in range(6):
  w=35-j*2;y=54+j*6
  quad([(w,y),(147-w,y),(149-w,y+6),(w-2,y+6)],[(176,174),(207,158),(211,163),(180,179)],.40+j*.15)
  rgba[y, w:148-w,:3]=46+j*11
  rgba[y+5,w:148-w,:3]=12
 return Image.fromarray(rgba)
def cavemouth(rgb):
 # Straighten the sloping lintel while keeping the rough original rock silhouette.
 from scipy.ndimage import map_coordinates
 y,x=np.indices((92,144))
 u=48+x*.83
 v=77-(u-40)*.50+y*1.02
 rgba=np.zeros((92,144,4),'u1')
 for k in range(3):rgba[:,:,k]=map_coordinates(rgb[:,:,k],[v,u],order=1)
 rgba[:,:,3]=np.where((y>4+np.sin(x/9)*2)&(y<89-((x-72)/20)**2)&(x>np.maximum(12-y*.5,3)+np.sin(y/5)*2)&(x<136+np.cos(y/4)*3),255,0)
 return Image.fromarray(rgba)
