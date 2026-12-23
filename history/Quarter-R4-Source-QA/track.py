from pathlib import Path
import struct,subprocess
a=Path('/dev/shm/quarter16/seed7');b=Path('/dev/shm/r33/seed7')
def read(p):return [list(map(int,l.split()))for l in p.open() if l[0].isdigit()]
for name,source in [('old',a/'7-1'),('new',b/'play7')]:
 with open(name+'.track','wb') as f:
  for l in read(source):f.write(struct.pack('<III',l[3],l[4],l[12]))
 for tag,rom,snap in [('r2','prev/base.gba',a/'s7'),('r3','base.gba',b/'s7'),('r4','Diablo-Quarter-v0.8.1-P3-R4.gba',Path('/dev/shm/r34/seed7/s7'))]:
  if not Path(rom).exists() or not snap.exists():continue
  p=Path('/dev/shm/'+tag+name)
  with p.open('w')as out:subprocess.run(['./track',rom,str(snap),'1','0','0',name+'.track'],stdout=out,check=True)
  z=read(p);print(tag,name,sum(i[1]!=j[1]for i,j in zip(z,z[1:])),sum(i[2]!=j[2]for i,j in zip(z,z[1:])))
