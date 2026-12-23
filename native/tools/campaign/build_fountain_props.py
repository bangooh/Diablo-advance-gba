"""Build one terrain-cache image per fountain from the user's MPQ."""
import hashlib
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT), str(ROOT / "tools")]
import mpyq
from build_lamp_flames import decode
from mpq_read import read_mpq

arc = mpyq.MPQArchive(sys.argv[1], listfile=False)
palette = (ROOT / "L1.PAL").read_bytes()
values = re.search(r'palette\[.*?=\s*\{([^}]+)', (ROOT / 'assets.h').read_text())[1]
colors = [tuple((v >> k & 31) * 255 // 31 for k in (0, 5, 10)) for v in map(int, values.split(','))]
lut = [min(range(168), key=lambda j: sum((colors[j][k]-palette[3*i+k])**2 for k in range(3)))
       for i in range(256)]
pixels = []
spec = []
out = ["/* Stable CEL anchors. Native object frame 1, SHA-256 of each source. */"]
for name,width in (("Bloodfnt",96),("Pfountn",128),("Mfountn",128),("Tfountn",128)):
    path = 'Objects\\' + name + '.CEL'
    raw = read_mpq(arc,path)
    out.append("/* %s  %s */" % (path,hashlib.sha256(raw).hexdigest()))
    frame = decode(raw,1,width)
    assert len(frame) in (96,128) and struct.unpack_from('<I',raw)[0] in (8,10)
    coords = [(x,y) for y,row in enumerate(frame) for x,v in enumerate(row) if v>=0]
    x0,x1 = min(x for x,y in coords),max(x for x,y in coords)+1
    y0,y1 = min(y for x,y in coords),max(y for x,y in coords)+1
    # Anchor the foot on the center of the basin, including the rear rim.
    spec.append((len(pixels),x1-x0,y1-y0,(x1-x0)//2,y1-y0-(12 if width==96 else 17)))
    pixels.extend(255 if v<0 else lut[v] for row in frame[y0:y1] for v in row[x0:x1])
out.append('static const QuestPropFrame fountainFrames[]={' + ','.join('{'+','.join(map(str,r))+'}' for r in spec)+'};')
out.append('static const u8 fountainPixels[]={' + ','.join(map(str,pixels))+'};')
(ROOT/'campaign/fountain_props.h').write_text('\n'.join(out)+'\n')
print('Fountain pixel bytes',len(pixels),spec)
