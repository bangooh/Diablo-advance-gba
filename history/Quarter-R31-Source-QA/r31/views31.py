from lab import *
import numpy as np
def check(k):
 frames=[]
 for ver in ['r30.gba','r31/r31.gba']:
  s='check31_%s_%s'%(ver.split('/')[-1],k)
  b=run(s,1,'clear 40 down 10 b20375c0=1 w20375ca=980 w20375cc=2c80 b20375ce=%x b20375cf=0 '%k+tp(9,46)+''.join(f' w2028a4c={a*32:x} b20376f4=1 40 'for a in range(8)),ver)
  p=Path('tests')/s
  pics=sorted(p.glob('[0-9]*.png'),key=lambda x:int(x.stem))[-8:]
  frames.append(np.stack([np.asarray(Image.open(x))for x in pics]))
 z=np.any(frames[0]!=frames[1],axis=-1)
 print(k,z.sum(axis=(1,2)),flush=True)
 for j in [3,4,5]:
  Image.fromarray(np.concatenate([v[j]for v in frames],axis=1)).save(f'r31/w{k}_{j}.png')
pool(check,[28,29,30,31])
