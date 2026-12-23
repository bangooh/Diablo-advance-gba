from pathlib import Path
from PIL import Image
import numpy as np
for a,b in [('../r14/near','near'),('oldangle','oblique')]:
 for s in (0,7,17):
  for f in range(1,17):
   x,y=[np.asarray(Image.open(f'{p}/{s}-{f}/out.png').convert('RGB')).astype(int) for p in (a,b)]
   n=np.any(x!=y,2).sum()
   if f<=4:assert n==0
   print(b,s,f,n)
