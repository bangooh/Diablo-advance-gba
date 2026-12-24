"""Convert the inventory panels and the 154 project cursor bindings."""
import json, re, struct, sys
from PIL import Image
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'generated'
SRC = ROOT / 'source_assets/inventory'
SRC.mkdir(exist_ok=True)
if len(sys.argv) > 1:
    import mpyq
    from extract_assets import read_mpq
    archive = mpyq.MPQArchive(sys.argv[1], listfile=False)
    for name in ['Inv', 'Inv_rog', 'Inv_Sor', 'Objcurs']:
        (SRC / (name + '.CEL')).write_bytes(read_mpq(archive, 'Data\\Inv\\' + name + '.CEL'))
    (SRC / 'town.pal').write_bytes(read_mpq(archive, 'Levels\\TownData\\Town.PAL'))

def cel(raw, frame, width, clipped=False):
    start, end = struct.unpack_from('<II', raw, frame * 4)
    data = raw[start:end]
    p = struct.unpack_from('<H', data)[0] if clipped else 0
    pixels = bytearray()
    while p < len(data):
        run = data[p]; p += 1
        if run >= 128:
            pixels.extend(bytes(256 - run))
        else:
            assert p + run <= len(data)
            pixels.extend(data[p:p + run]); p += run
    assert len(pixels) % width == 0
    return Image.frombytes('P', (width, len(pixels) // width), bytes(pixels)).transpose(Image.Transpose.FLIP_TOP_BOTTOM)

rawpal = (SRC / 'town.pal').read_bytes()
palette = [tuple(rawpal[i:i+3]) for i in range(0, 768, 3)]
# OBJ bank5 remains the live potion belt palette. All other banks are restored
# from base_palette on close; automap/world sprites are hidden in this view.
allowed = [i for i in range(1, 256) if not 80 <= i < 96]
lut = [0] + [min(allowed, key=lambda j: sum((palette[j][k]-palette[i][k])**2 for k in range(3))) for i in range(1, 256)]
black = min(allowed, key=lambda j: sum(c*c for c in palette[j]))

for name in ['Inv', 'Inv_rog', 'Inv_Sor']:
    im = cel((SRC/(name+'.CEL')).read_bytes(), 1, 320)
    assert im.size == (320, 352), im.size
    im.putpalette(rawpal); im.save(SRC/(name+'.png'))
    im = im.resize((120,128),Image.Resampling.NEAREST).point([black]+lut[1:])
    canvas = Image.new('P',(128,128)); canvas.paste(im,(8,0))
    canvas.putpalette(rawpal); canvas.save(SRC/(name+'-gba.png'))
icons, pixels = [], bytearray()
cursor = (SRC/'Objcurs.CEL').read_bytes()
for kind,(frame,width,w,h,remap) in enumerate(json.loads((ROOT/'bindings.json').read_text())):
    im = cel(cursor,frame,width,True)
    im.putpalette(rawpal)
    im.save(SRC/f'item-{kind:02}.png')
    icon = im.resize((w,h),Image.Resampling.NEAREST)
    icons.append('{%d,%d,%d}' % (len(pixels),w,h))
    pixels.extend((icon.point(lut) if remap else icon).tobytes())
(OUT/'icons.h').write_text('static const unsigned portIcons[][3]={'+','.join(icons)+'};\n'
    'static const unsigned char portIconPixels[]={'+','.join(map(str,pixels))+'};\n')
data = (OUT/'town_dialogue_text.lz').read_bytes()
(OUT/'dialogue_text.inc').write_text('const uint8_t asset_town_dialogue_text[]={'+','.join(map(str,data))+'};\n')
font = (ROOT/'info_font.h').read_text().split('=')[1].split(';')[0]
small = bytes(map(int,re.findall(r'\d+',font)))
assert len(small)==640
(ROOT/'source_assets/exocet/exocet-5x5-1bpp.bin').write_bytes(small)
npc = ROOT/'source_assets/npc_ui_stage62'
npc.mkdir(exist_ok=True)
(npc/'PentSpn2.CEL').write_bytes(read_mpq(archive,r'Data\PentSpn2.CEL'))
(npc/'Town.PAL').write_bytes(rawpal)
