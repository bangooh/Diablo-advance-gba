from metric import *
from original import fetch
from pathlib import Path
from hashlib import sha256
from scipy.spatial import cKDTree
from scipy.ndimage import gaussian_filter1d,map_coordinates,distance_transform_edt
assert sha256(b).hexdigest()=='f0b06203d63343de2c687fb86e841f6f134f6126293f5417a56213f33e77ca8e'
for ext in ('min','til','pal','cel'):
 Path('l3.'+ext).write_bytes(fetch('levels\\l3data\\l3.'+ext))
import floor as src
out=raw.copy()
def blend(a,w):
 colors=np.unique(a);tree=cKDTree(pal[colors].astype(float))
 pixels=pal[a].astype(float)
 edge=np.concatenate([pixels[:,:3],pixels[:,-3:]],axis=1)
 base=np.median(edge,axis=(0,1))
 # Keep a sample of the source relief along the shared border.
 target=.52*base+.48*pixels[0,0]
 for i in range(w):
  mix=.5+.5*np.cos(np.pi*i/w)
  for c in [i,31-i]:
   p=pixels[:,c]*(1-mix)+target*mix
   a[:,c]=colors[tree.query(p)[1]]
 assert np.all(a[:,[0,-1]]==a[0,0])
 return a
mats=np.array([0,1,2,3,6,7,8,9])
for shade in range(16):
 idx=0x1837f48+40960*mats[:,None,None]+shade*2560+np.arange(2560).reshape(80,32).T
 out[idx]=blend(raw[idx],3)
for lo,hi,w in [(0,240,5),(240,751,5),(751,982,7)]:
 a=tex[lo:hi].copy()
 z=blend(a,w)
 # All occurrences of a shared strip have the same local x.
 out[ind[lo:hi]]=z
 assert np.array_equal(out[ind[lo:hi]],z)
 print(lo,hi,np.count_nonzero(z!=tex[lo:hi]))
# Reproject 4 L3 diamonds onto one repeatable square.
y,x=np.indices((16,16));square=np.zeros((32,32,3))
for j,id in enumerate(src.tiles[6]):
 a=src.diamond(id)
 a=a[tuple(distance_transform_edt(a==0,return_distances=False,return_indices=True))]
 rgb=src.pal[a].astype(float)
 u,v=(j%2)*16,(j//2)*16
 square[v:v+16,u:u+16]=np.stack([map_coordinates(c,[.5+x+y,31.5+(x-y)*2],order=1,mode='nearest')for c in rgb.transpose(2,0,1)],2)
for a in [square,square.transpose(1,0,2)]:
 avg=(a[0]+a[-1])/2
 for j,k in enumerate([1,.55,.18]):
  for h in [j,-1-j]:a[h]=a[h]*(1-k)+avg*k
tree=cKDTree(pal[:168].astype(float))
for s in range(16):
 p=0xa87f6+s*1024
 pic=tree.query(np.clip(square*1.12*(15-s)/15,0,255))[1].astype('u1')
 if s==15:pic[:]=167
 out[p:p+1024]=pic.ravel()
 if not s:
  print('black',np.count_nonzero(pal[pic].max(2)==0),'mean',pal[pic].mean())
  Image.fromarray(pal[np.tile(pic,(2,3))]).resize((384,256),0).save('new.png')
assert len(out)==33554432
Path('Diablo-Quarter-v0.8.1-P3-R16.gba').write_bytes(out.tobytes())
print(sha256(out).hexdigest())
