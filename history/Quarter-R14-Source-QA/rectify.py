from assets import *
from scipy.ndimage import map_coordinates,distance_transform_edt
pal=np.frombuffer(fetch('levels\\l1data\\l1.pal'),np.uint8).reshape(-1,3).astype(float)
v=np.fromfile('palette.bin','<u2')
gba=np.array([[(int(k)>>s&31)*255//31 for s in (0,5,10)] for k in v[:168]],dtype='i')
from scipy.spatial import cKDTree
tree=cKDTree(gba)
def sample(a,x,y):
 fill=a[tuple(distance_transform_edt(a==0,return_distances=False,return_indices=True))]
 return np.stack([map_coordinates(c,[y,x],order=1,mode='nearest') for c in pal[fill].transpose(2,0,1)],2)
def wall(k,j):
 a,ax,_=list(frames(k))[j];right=k=='rshrineg'
 if not right and j>=11:a=np.pad(a,((0,0),(1,0)))
 if right:
  a=a[:,::-1]; a=a[:,len(a[0])-ax-34:]
 # Undo the iso displacement independently on the inset panel and columns.
 Y,X=np.indices((41,24));u=X/23
 l,r=(14,37) if not right else (13,36)
 x=np.interp(X,[0,3,6,17,20,23],[l-4,l,l+4,r-4,r,r+4])
 y=np.interp(Y,[0,9,12,30,36,40],[12,25,31,58,65,71])-(x-(l+r)/2)*.49
 y+=np.where((X>=6)&(X<=17),-3.,0.)
 top=np.interp(X,[0,3,6,9,12,15,18,20,23],[21,20,12,8,6,8,13,19,21])
 y=np.where(Y<=9,top+(25-top)*Y/9-(x-(l+r)/2)*.46,y)
 # The projecting floor slab has different axes from the vertical masonry.
 bed=(Y>=36)&(X>=5)&(X<=18)
 x=np.where(bed,17+(X-5)*1.52+(Y-36)*3.1,x)
 y=np.where(bed,70-(X-5)*.72+(Y-36)*1.62,y)
 panel=(X>=6)&(X<=17)&(Y>=9)&(Y<35)
 x=np.where(panel,np.interp(X,[6,11.5,17],[l+3,l+9.5,l+16]),x)
 y=np.where(panel,22+(Y-9)*1.62-(x-l-9.5)*.35,y)
 front=sample(a,x,y)
 yy,xx=np.indices((41,8));side=sample(a,9+xx*.44,20+yy*1.24+xx*.27)
 yy,xx=np.indices((8,24));cap=sample(a,14+xx*.86-yy*.7,11-xx*.27-yy*.28)
 t=np.zeros((49,32,3));t[:41,:24]=front*(1.23 if right else 1.07)
 t[:41,24:]=side.mean(2,keepdims=True)*np.array([.88,.88,.94]);t[41:,:24]=cap;t[41:,24:]=t[41:,23:24]
 return tree.query(t)[1].astype('u1')
def bowl(k,j):
 a=list(frames(k))[j][0];goat=k=='goatshrn'
 h,w=(33,44) if goat else (29,38)
 Y,X=np.indices((h,w));x=X*(a.shape[1]-1)/(w-1)
 if goat:
  y=np.interp(Y,[0,14,27,32],[0,18,43,49])
  y=np.where((Y<16)&(abs(x-29)>18),Y*1.29,y)
 else:y=np.interp(Y,[0,9,28],[0,18,47])
 rgb=sample(a,x,y)*(1.12 if goat else 1.66)
 mask=map_coordinates(a,[y,x],order=0,mode='nearest')!=0
 if not goat:
  from scipy.ndimage import binary_fill_holes
  mask|=binary_fill_holes(mask)|( ((X-18.5)/18)**2 + ((Y-14)/14)**2 < .94 )
  from scipy.ndimage import binary_closing,binary_opening
  mask=binary_opening(binary_closing(np.pad(mask,2),iterations=2))[2:-2,2:-2]
 # Choose a local palette from the original image in the shared display space.
 from scipy.cluster.vq import kmeans
 centers=kmeans(rgb[mask],15,iter=4,seed=42)[0]
 lut=tree.query(centers)[1].astype('u1')
 idx=cKDTree(gba[lut]).query(rgb)[1].astype('u1')
 idx[~mask]=15
 table=np.full(16,255,'u1');table[:len(lut)]=lut
 b=idx.ravel()
 return table[idx],table.tobytes()+(b[::2]+16*b[1::2]).tobytes()
if __name__=='__main__':
 from PIL import Image
 d=Path('textures');d.mkdir(exist_ok=True)
 for k in ('lshrineg','rshrineg','goatshrn','cauldren'):
  for j in range(len(list(frames(k)))):
   t=wall(k,j) if 'shrineg' in k else bowl(k,j)[0]
   rgba=np.zeros((*t.shape,4),'u1');mask=t!=255
   rgba[mask,:3]=gba[t[mask]];rgba[mask,3]=255
   Image.fromarray(rgba).save(d/f'{k}-{j:02}.png')
