from pathlib import Path
import csv
rows=[l.split()for l in open('log/perf.log')]
r=Path('QR50HQ.gba').read_bytes();s=Path('QR51HQ.gba').read_bytes()
with open('log/pixels.txt','w')as f:
 for i,j in [(0xb89e4,0x1042b4),(0x71ba78,0x148a730),(0x45c000,0x45d000),(0x1f6d48,0x1f6f48)]:
  assert r[i:j]==s[i:j];print(hex(i),hex(j),'unchanged',file=f)
 with open('results.csv','w')as g:
  w=csv.writer(g);w.writerow(['ID','R50 FPS','R51 FPS','matched offset in refreshes','different pixels'])
  for a,b in zip(rows[:8],rows[8:]):
   t=a[1];assert t==b[1]
   x=Path(f'QR50HQ-{t}.rgb').read_bytes();y=Path(f'QR51HQ-{t}.rgb').read_bytes()
   off=0
   if x!=y:
    off=-2
    x=Path(f'cmp/QR50HQ-{t}-10.rgb').read_bytes()
    y=Path(f'cmp/QR51HQ-{t}-8.rgb').read_bytes()
   assert x==y and len(x)==153600
   print('matched',t,len(x),off,file=f)
   w.writerow([t,a[2],b[2],off,0])
