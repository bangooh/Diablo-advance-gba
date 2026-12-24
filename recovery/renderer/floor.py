from pathlib import Path
import re,json,sys
from build_monsters import mpyq,read_mpq
from extract_assets import pieces
p=Path(__file__).resolve().parent
a=mpyq.MPQArchive(sys.argv[1],listfile=False)
def read(f):
 return read_mpq(a,'Levels\\L1Data\\'+f)
for f in ['L1.TIL','L1.SOL']:
 (p/f).write_bytes(read(f))
import build_layout
s=(p/'dungeon_map.h').read_text()
cells=list(map(int,re.search(r'dungeonCells\[6400\]=\{([^}]+)',s).group(1).split(',')))
ids=list(map(int,re.search(r'dungeonPieces\[6400\]=\{([^}]+)',s).group(1).split(',')))
used=[2,4,7,23]+[v for v in sorted(set(v for v,c in zip(ids,cells) if c)) if v not in [2,4,7,23]]
mapid=[used.index(v) if c else 0 for v,c in zip(ids,cells)]
s+='static const u8 dungeonFloor[6400]={'+','.join(map(str,mapid))+'};\n'
(p/'dungeon_map.h').write_text(s)
ps=pieces(read('L1.CEL'),read('L1.MIN'))
lut=json.loads((p/'floor.json').read_text())
arrays=[]
for idx in used[:4]:
 im=ps[idx-1]
 pixels=[lut[str(im.getpixel((32+u-v,129+((u+v)*30+31)//62)))] for v in range(32) for u in range(32)]
 arrays.append('{'+','.join(map(str,pixels))+'}')
(p/'floor_assets.h').write_text('static const u8 original_floor[4][1024]={'+','.join(arrays)+'};\n')
