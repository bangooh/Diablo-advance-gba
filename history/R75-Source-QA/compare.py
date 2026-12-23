import subprocess as sp,statistics
from pathlib import Path
for r in [74,75]:
 for k in ['0','10','20','40','80']:
  f='t%d-%s'%(r,k)
  sp.run(['./perfexe','QR%d.gba'%r,'-raw','480:'+k],stdout=sp.DEVNULL,stderr=open(f,'w'),check=True)
  video=[l.split()[1] for l in open(f) if l.startswith("V ")]
  rows=[l.split() for l in open(f) if l.startswith('F ')]
  flips=[i for i in range(1,len(rows)) if rows[i][1]!=rows[i-1][1]]
  ticks=[b-a for a,b in zip(flips,flips[1:])]
  print(f,len(flips),round(len(flips)*59.7275/480,2),statistics.median(ticks),max(ticks),len([t for t in ticks if t>=12]),rows[-1][2:4],round((int(video[-1])-int(video[0]))*59.7275/480,2),flush=True)
