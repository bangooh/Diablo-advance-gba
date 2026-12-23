"""Keep every native face used by this fixed L1 map, byte-for-byte."""
from pathlib import Path
import hashlib,json,re
R=Path(__file__).resolve().parent
header=R/'wall_catalog.h'
if (R/'terrain-bank-manifest.json').exists():
 m=json.loads((R/'terrain-bank-manifest.json').read_text())
 assert hashlib.sha256((R/'wall-textures.bin').read_bytes()).hexdigest()==m['sha256']
 pieces=set(map(int,re.search(r'dungeonPieces\[.*?\]\s*=\s*\{([^}]+)',(R/'dungeon_map.h').read_text())[1].split(',')))|{3,6}
 assert pieces.issubset(set(m['map_pieces'])), 'Map uses new native pieces; regenerate the full wall catalog then compact it again'
 print('Verified compact native wall bank:',m['textures'],'textures');raise SystemExit
s=header.read_text();pairs=[tuple(map(int,p)) for p in re.findall(r'\{(\d+),(\d+)\}',s)]
a=(R/'dungeon_map.h').read_text();pieces=set(map(int,re.search(r'dungeonPieces\[.*?\]\s*=\s*\{([^}]+)',a)[1].split(',')))|{3,6}
used=sorted({0}|{v for p in pieces for v in pairs[p]});mapping={old:new for new,old in enumerate(used)}
raw=(R/'wall-textures.bin').read_bytes();stride=16*2560
assert len(raw)==413*stride and len(pairs)==454
bank=b''.join(raw[v*stride:(v+1)*stride] for v in used)
s=re.sub(r'#define WALL_TEXTURE_COUNT \d+', '#define WALL_TEXTURE_COUNT '+str(len(used)),s)
it=iter(pairs)
s=re.sub(r'\{(\d+),(\d+)\}',lambda m:'{'+','.join(str(mapping.get(v,0)) for v in next(it))+'}',s)
header.write_text(s);(R/'wall-textures.bin').write_bytes(bank)
m=dict(textures=len(used),bytes=len(bank),source_sha256=hashlib.sha256(raw).hexdigest(),sha256=hashlib.sha256(bank).hexdigest(),original_texture_ids=used,map_pieces=sorted(pieces),note='All native faces referenced by the current map, plus door-return substitutions 3/6, preserved exactly.')
(R/'terrain-bank-manifest.json').write_text(json.dumps(m,indent=2)+'\n');print('Compacted wall bank',len(used),'textures',len(bank),'bytes')
