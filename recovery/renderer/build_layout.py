from pathlib import Path
import re,struct,subprocess,json,hashlib
from collections import deque
from PIL import Image,ImageDraw
root=Path(__file__).parent
subprocess.run(['gcc','-O2',str(root/'layout_host.c'),'-o',str(root/'layout_host')],check=True)
til=struct.unpack('<'+'H'* (len((root/'L1.TIL').read_bytes())//2),(root/'L1.TIL').read_bytes())
sol=(root/'L1.SOL').read_bytes()
doors={44,51,214,46,56}
for seed in range(20261205,20261255):
 raw=subprocess.check_output([str(root/'layout_host'),str(seed)]);assert len(raw)==1600
 walk=[];pcs=[]
 for z in range(80):
  for x in range(80):
   macro=raw[(z//2)*40+x//2];piece=til[(macro-1)*4+(z&1)*2+(x&1)]+1
   pcs.append(piece);walk.append(2 if piece in doors else int(not(sol[piece-1]&1)))
 ui=raw.index(64);up=(ui%40*2+2,ui//40*2+2)
 di=raw.index(59);down=(di%40*2+1,di//40*2+1)
 if not walk[up[1]*80+up[0]]:continue
 start=up[1]*80+up[0];q=deque([start]);dist={start:0}
 while q:
  i=q.popleft();x=i%80;z=i//80
  for xx,zz in [(x-1,z),(x+1,z),(x,z-1),(x,z+1)]:
   j=zz*80+xx
   if 0<=xx<80 and 0<=zz<80 and walk[j] and j not in dist:dist[j]=dist[i]+1;q.append(j)
 if len(dist)==sum(bool(v) for v in walk) and down[1]*80+down[0] in dist:break
else:raise RuntimeError('No connected layout')
(root/'layout.bin').write_bytes(raw)
h=['#define MAP_SIZE 80',f'#define START_X {up[0]*256+128}',f'#define START_Z {up[1]*256+128}',f'#define DOWN_X {down[0]}',f'#define DOWN_Z {down[1]}']
h+=['static const u8 dungeonCells[6400]={'+','.join(map(str,walk))+'};']
h+=['static const u16 dungeonPieces[6400]={'+','.join(map(str,pcs))+'};']
# Existing zombie demo: one reachable enemy near entrance, with space around it.
candidates=[i for i in dist if 4<=dist[i]<=7 and walk[i]==1 and all(walk[i+d]==1 for d in [-1,1,-80,80])]
monster=max(candidates,key=lambda i:i//80) if candidates else max(dist,key=lambda i:-abs(dist[i]-6))
h+=[f'#define MONSTER_X {(monster%80)*256+128}',f'#define MONSTER_Z {(monster//80)*256+128}']
(root/'dungeon_map.h').write_text('\n'.join(h)+'\n')
