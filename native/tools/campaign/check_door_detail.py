"""Compare isolated door pixels to a WALL_HALF_NEAR=0 oracle.
Exclude the independently timed player animation; the door sits right of x166.
Prior ROM must fail the same comparison, proving this fixture detects the bug.
"""
from pathlib import Path
from PIL import Image
import numpy as np
R=Path(__file__).resolve().parents[2]/'build'
old=[]
for i in range(6):
 images=[np.array(Image.open(R/('door-detail-'+name)/f'floor{i:02}.ppm'))[:112,166:] for name in ['current','oracle','before']]
 a,b,c=images
 d=int(np.any(a!=b,axis=2).sum());o=int(np.any(c!=b,axis=2).sum());old.append(o)
 print(i,'current vs full-detail',d,'before vs full-detail',o)
 assert d==0
assert sum(old)>0
print('PASS six door distances match full-detail oracle; prior version fails same oracle')
