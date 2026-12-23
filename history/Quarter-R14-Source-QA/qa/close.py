import numpy as np
from pathlib import Path
for p in sorted(Path("near").glob('*-*/shots/*.rgb')):
 if p!=max(p.parent.glob('*.rgb'),key=lambda f:int(f.stem)):continue
 a,b=[np.fromfile(q,'u1').reshape(160,240,4)[:112] for q in (p,'nearbase/'+str(p)[5:])]
 count=(a!=b).any(axis=2).sum()
 print(p.parts[1],count)
