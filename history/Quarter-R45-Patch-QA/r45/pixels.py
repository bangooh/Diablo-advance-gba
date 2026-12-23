from collections import Counter
from pathlib import Path
from PIL import Image
for r in (43,45):
 files=list(Path('r'+str(r)).glob('[0-9]*/*.png'))
 c=Counter()
 for f in files:
  im=Image.open(f).convert('RGB').crop((0,0,240,107))
  for n,(red,g,h) in im.getcolors(10000):
   if h>red+9 and h>g+8:c[(red,g,h)]+=n
 print(r,len(files),sum(c.values()),c.most_common(25))
for pattern in ('actor*.png','a?_*.png','sk*.png'):
 files=list(Path('visual/Quarter-R45-Visual-Audio').glob(pattern))
 print(pattern,len(files),sum(n for f in files for n,(red,g,h) in Image.open(f).convert('RGB').crop((0,0,240,107)).getcolors(10000) if h>red+9 and h>g+8))
