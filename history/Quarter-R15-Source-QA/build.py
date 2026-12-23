from panel import *
from scipy.ndimage import gaussian_filter1d
from hashlib import sha256
from pathlib import Path
assert sha256(b).hexdigest()=='cda92e097d32c5040afa0fb2b76ccbb0f6142d910140b7769602c308b2d53fee'
# Detect coherent diagonals from adjacent column bands at two scales.
def slopes(a):
 s=[]
 for d in (4,7):
  k=np.arange(-d,d+1)
  err=np.stack([np.mean(np.abs(a[:,:-d,10:70]-a[:,d:,10+i:70+i]),axis=2)for i in k],axis=-1)
  err=gaussian_filter1d(err,2,axis=1)
  v=np.exp(-9*(err-err.min(2,keepdims=True))/(err.mean(2,keepdims=True)+.3))
  angle=(v@k)/(v.sum(2)*d)
  s.append(np.pad(angle,((0,0),((d+1)//2,d//2)),mode='edge'))
 return np.mean(s,0)
def flatten(a,strength):
 ang=slopes(a)
 ang=np.where(abs(ang)<.13,0,ang)
 disp=np.cumsum(ang,axis=1)
 disp-=disp.mean(1,keepdims=True)
 return np.clip(disp*strength,-10,10)
x=np.arange(32);y=np.arange(80)
cor=np.zeros_like(g)
# Cathedral courses are horizontal. No bake-in perspective.
for start,end,trim,rate in [(0,240,12,.84),(240,751,5,1.95),(751,982,2,.87)]:
 d=flatten(g[start:end],rate)
 cor[start:end]=trim*(1-y/79)+d[:,:,None]*np.minimum(1,np.minimum((y+trim)/11,(79-y)/10))
# One stored column may have multiple users. Keep all references identical.
idx,inverse=np.unique(t.ravel(),return_inverse=True)
r=np.zeros((len(idx),80))
np.add.at(r,inverse,cor.reshape(-1,80))
r/=np.bincount(inverse)[:,None]
src=np.clip(np.rint(y+r),0,79).astype(int)
target=idx[:,None]+0x29f180+32*y
assert target.min()==0x2bdc80 and target.max()<0x45fe80
out=raw.copy()
out[target]=raw[idx[:,None]+0x29f180+32*src]
new=out[ind]
assert np.array_equal(out[:0x2bdc80],raw[:0x2bdc80]) and np.array_equal(out[0x45fe80:],raw[0x45fe80:]) and len(out)==33554432
dest=Path('Diablo-Quarter-v0.8.1-P3-R15.gba')
dest.write_bytes(out.tobytes())
print(sha256(out).hexdigest())
panel(new,'after')
for l,h in [(0,240),(240,751),(751,982)]:
 print(l,h,(tex[l:h]!=new[l:h]).any((1,2)).sum())
 for a in (g[l:h],pal[new[l:h]].mean(-1)):
  print('median',np.median(abs(slopes(a))),'mean',abs(slopes(a)).mean())
