from PIL import Image
from collections import Counter
from pathlib import Path
def blue(c):r,g,v=c;return v>r+9 and v>g+8
for t in (14,26,30,54):
 old,new,delta=Counter(),Counter(),Counter()
 for j in range(5):
  a,b=[Image.open(Path('visual')/p/('sk%d-%d.png'%(t,j))).convert('RGB') for p in ('Quarter-R43-StableView','Quarter-R45-Visual-Audio')]
  for rect in [(15,10,108,98),(158,10,211,98)]:
   for x,y in zip(a.crop(rect).getdata(),b.crop(rect).getdata()):
    if blue(x):old[x]+=1
    if blue(y):new[y]+=1
    if x!=y:delta[x]+=1
 print(t,sum(old.values()),sum(new.values()),new.most_common(5),sum(delta.values()))
