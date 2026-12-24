"""Create only the WLS arrays needed by the native costume encoder."""
import json
import re
import sys
from pathlib import Path

from build_monsters import decode, mpyq, read_mpq
from build_idle_feet import region, paste
import clean_sprite_fringe as clean

BOXES = [(53,87,64,95), (44,84,54,92), (43,80,78,88), (68,84,78,92),
         (59,88,70,96), (49,88,57,96), (42,83,78,91), (65,87,73,95)]

def poses(archive, recipe, palette):
    lut = {int(k):v for k,v in recipe['lut'].items()}
    values = re.search(r'palette\[.*?\]\s*=\s*\{([^}]+)',palette)[1].split(',')
    pal = [tuple((int(v)>>s)&31 for s in (0,5,10)) for v in values]
    material = clean.opaque_material(pal) - set(clean.FRINGE.values())
    blue = {i for i,(r,g,b) in enumerate(pal) if b>max(r,g)} | set(clean.FRINGE.values())
    for name, action, width in [('player','AS',96), ('attack','AT',128), ('walk','AW',96)]:
        raw = read_mpq(archive, fr'PlrGFX\Warrior\WLS\WLS{action}.CL2')
        for direction, group in enumerate(decode(raw, width)):
            box = BOXES[direction]
            for k, (height, rows) in enumerate(group):
                ident = f'{name}_{direction}_{k}'
                frame = bytearray([255]) * (122*99)
                for y, row in enumerate(rows, 102-height):
                    for x, v in enumerate(row, 61-width//2):
                        if v>=0 and 0<=x<122 and 0<=y<99:
                            frame[y*122+x] = v
                if name == 'player':
                    if k == 0:
                        foot = region(frame,122,box)
                    else:
                        paste(frame,122,box,foot)
                data = bytes(lut[i] if i!=255 else 255 for i in frame)
                fixed = box if name == 'player' and k else None
                cleaned, _ = clean.frame_filter(data,122,99,material,blue,fixed)
                for i in recipe['edges'].get(ident, []):
                    cleaned[i] = clean.FRINGE[data[i]]
                yield 'static const u8 '+ident+'[]={'+','.join(map(str,cleaned))+'};'

if __name__ == '__main__':
    archive = mpyq.MPQArchive(sys.argv[1], listfile=False)
    try:
        dest = Path('assets.h')
        palette = dest.read_text()
        lines = poses(archive, json.loads(Path(sys.argv[2]).read_text()), palette)
        dest.write_text('\n'.join(lines)+'\n'+palette)
    finally:
        archive.file.close()
