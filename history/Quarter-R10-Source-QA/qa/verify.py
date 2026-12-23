from pathlib import Path
import numpy as np
changed={5,21,22,23,24,25,26,27,32,33,34}
for state,old,angles in [('active','current',4),('used','used',2)]:
 for k in range(1,35):
  scores=[]
  for i in range(angles):
   files=[Path(f'{p}/{k}-{64*i}/shots/19.rgb') for p in (state,'../r9/'+old)]
   x,y=[np.fromfile(p,np.uint8).reshape(160,240,4) for p in files]
   scores.append(int((x!=y).any(2).sum()))
  print(state,k,*scores)
  if k not in changed:assert not any(scores)
  if state=='active' and k in changed:assert all(scores)
