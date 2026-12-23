from floor import *
from scipy.ndimage import distance_transform_edt
from scipy.spatial import cKDTree
from inspectwall import pal as gba
y,x=np.indices((32,32))
solid=[167,155,134,113,105,67,49,35]
decode=np.array(list(range(232,248,2))+solid,'u1')
decode.tofile('decode.bin')
colors=[]
for p in ['l3','l3pfoul','l3pwater']:
 a=np.fromfile(p+'.pal','u1').reshape(-1,3)[1:32:2].astype(int)//8
 colors.extend(list(a@[1,32,1024])*2)
np.array(colors,'<u2').tofile('colors.bin')
ids=[];pics=[]
for i in range(560):
 try:k=diamond(i)
 except:continue
 if not ((k>0)&(k<=31)).any():continue
 assert 55<=i<=160
 k=k[tuple(distance_transform_edt(k==0,return_distances=False,return_indices=True))]
 v=k[(x+y+1)//2,31+x-y]
 tex=np.where(v<=31,(v-1)//4,8+cKDTree(gba[solid].astype(float)).query(pal[v].astype(float)*1.05)[1])
 ids.append(i);pics.append(tex.reshape(4,8,4,8).transpose(0,2,1,3).reshape(16,64))
a=np.vstack(pics).astype('u1')
# Keep original blocks as representatives. Favor contour accuracy over wave phase.
v=a.astype(float)
feat=np.hstack([4*(a<8).astype(float),np.where(a<8,np.sin(v*np.pi/4),0),np.where(a<8,np.cos(v*np.pi/4),(v-11)*.28)])
dist=np.full(len(a),np.inf);order=[];best=np.zeros(len(a),int)
idx=np.where((a<8).all(1))[0]
for j in range(108):
 i=idx[j*len(idx)//24] if j<24 else np.argmax(dist)
 order.append(i)
 q=((feat-feat[i])**2).sum(1)
 best[q<dist]=j
 dist=np.minimum(dist,q)
tiles=a[order]
(tiles[:,::2]|(tiles[:,1::2]<<4)).tofile('compressed.bin')
look=np.zeros((106,16),'u1');look[np.array(ids)-55]=best.reshape(-1,16)+96
look.tofile('lookup.bin')
print(len(ids),'mask mismatch',np.mean((a<8)!=(tiles[best]<8)))
# Lower light levels use smaller sets of contour representatives.
from scipy.spatial.distance import cdist
coarse=[];decs=[decode];remap=[];fcolors=[]
for level,(factor,base) in enumerate([(0.60,226),(0.24,230),(0.085,250)]):
 idx=[0,4,8,12,16,20,np.argmax((tiles>=8).sum(1))]
 ft=(tiles<8).astype(float)
 for j in range(5):idx.append(np.argmax(cdist(ft,ft[idx]).min(1)))
 coarse.append(tiles[idx])
 z=cdist(ft,ft[idx]).argmin(1);z[z==0]=np.arange(len(z))[z==0]%6;remap.extend(z+204+level*12)
 values=[226,227,228,229,230,231,248,249,250,251,252,253][4*level:4*level+4]
 decs.append(list(np.repeat(values,2))+list(cKDTree(gba[1:168].astype(float)).query(gba[solid]*factor)[1]+1))
for p in ['l3','l3pfoul','l3pwater']:
 a=np.fromfile(p+'.pal','u1').reshape(-1,3)[[2,10,18,26]].astype(float)
 for factor in [.60,.24,.085]:fcolors.extend(((a*factor).astype(int)//8)@[1,32,1024])
np.array(fcolors,'<u2').tofile('dim.bin')
np.array(remap,'u1').tofile('remap.bin')
np.array(decs,'u1').tofile('decode.bin')
tiles=np.vstack([tiles]+coarse)
(tiles[:,::2]|(tiles[:,1::2]<<4)).tofile('compressed.bin')
# Use the same eight animated indices at every lava distance.
# Keep each shore's original stone indices and all three water falloffs.
lava=np.array(decs,'u1')
lava[:,:8]=lava[0,:8]
lava.tofile('emission.bin')
