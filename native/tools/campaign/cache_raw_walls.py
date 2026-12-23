"""Store exact dungeon wall texels in ROM to eliminate gameplay inflation.
The ROM bank is the immutable original-texture cache, independent of lighting.
"""
from pathlib import Path
import re,json,zlib,hashlib
r=Path(__file__).resolve().parents[2];hp=r/'campaign/region_art.h';bp=r/'campaign/region-walls.bin';mp=r/'campaign/region-art-manifest.json'
h=hp.read_text();m=json.loads(mp.read_text());bank=bp.read_bytes()
if m.get('wall_codec')=='raw':
 assert hashlib.sha256(bank).hexdigest()==m['sha256'];print('Raw wall cache already current');raise SystemExit
sizes=list(map(int,re.search(r'campaignWallSizes\[\]=\{([^}]+)',h)[1].split(',')));offsets=list(map(int,re.search(r'campaignWallOffsets\[\]=\{([^}]+)',h)[1].split(',')))
raw=b''.join(zlib.decompress(bank[o:o+n],-15)for o,n in zip(offsets,sizes));assert len(raw)==len(sizes)*2560;assert hashlib.sha256(raw).hexdigest()==m['source_pixel_hash']
h=re.sub(r'(campaignWallOffsets\[\]=\{)[^}]+',lambda x:x[1]+','.join(str(i*2560)for i in range(len(sizes))),h)
h=re.sub(r'(campaignWallSizes\[\]=\{)[^}]+',lambda x:x[1]+','.join('0'for i in sizes),h)
hp.write_text(h);bp.write_bytes(raw);m.update(wall_codec='raw',bytes=len(raw),sha256=hashlib.sha256(raw).hexdigest());mp.write_text(json.dumps(m,indent=2)+'\n');print('Exact raw wall bytes',len(raw))
