"""Import every L1 MIN piece's vertical faces and map native piece IDs."""
from pathlib import Path
from collections import Counter
import json
import re
import hashlib
from PIL import Image, ImageDraw, ImageFont
from extract_assets import pieces
import reduce_original_colors as color

ROOT = Path(__file__).resolve().parent
native = pieces((ROOT / 'L1.CEL').read_bytes(), (ROOT / 'L1.MIN').read_bytes())
pal = (ROOT / 'L1.PAL').read_bytes()
lut = [min(range(168), key=lambda j: sum((color.rgb[j][k] - pal[i * 3 + k]) ** 2 for k in range(3))) for i in range(256)]
remapped = [color.remap(lut[i], 'door') for i in range(256)]
transparent = bytes([255]) * 2560
bases = [transparent]
by_content = {transparent: 0}
faces = [(0, 0)]
records = []
def read_face(im, side):
    return [im.getpixel((u, 62 - u // 2 + v)) if side == 0 else im.getpixel((32 + u, 47 + u // 2 + v)) for v in range(80) for u in range(32)]

# Matching top microtiles identify these legacy foreground cutaways as the
# same wall family. They contain a raised floor cap, unsuitable as a vertical
# texture in a camera that already performs its own near-wall cutaway.
cutaway_counterparts = {30: 1, 32: 3, 34: 5, 35: 6, 38: 9, 39: 3}
mini_bytes = (ROOT / 'L1.MIN').read_bytes()
for source_id, target_id in cutaway_counterparts.items():
    # Validate that the defining upper-left/right microtiles are identical.
    a, b = (source_id - 1) * 20 + 4, (target_id - 1) * 20 + 4
    assert mini_bytes[a:a + 4] == mini_bytes[b:b + 4]
fill = [read_face(native[2], 0), read_face(native[5], 1)]
for piece, im in enumerate(native, 1):
    pair = []
    coverage = []
    for side in range(2):
        indices = read_face(im, side)
        base = bytes(remapped[index] if index else 255 for index in indices)
        if base not in by_content:
            by_content[base] = len(bases)
            bases.append(base)
        pair.append(by_content[base])
        coverage.append(sum(index != 0 for index in indices))
    # Keep the current solid boundary geometry. Composite transparent source
    # areas over the matching original masonry face rather than opening holes
    # through an impassable cell. Original opaque decoration remains intact.
    render_piece = cutaway_counterparts.get(piece, piece)
    render_im = native[render_piece - 1]
    source_pair = [read_face(render_im, side) for side in range(2)]
    selected = []
    for side in range(2):
        pixels = source_pair[side]
        if not any(pixels):
            pixels = source_pair[1 - side]
        base = bytes(remapped[index or fill[side][j]] for j, index in enumerate(pixels))
        if base not in by_content:
            by_content[base] = len(bases)
            bases.append(base)
        selected.append(by_content[base])
    faces.append(selected)
    records.append({'piece': piece, 'source_faces': pair, 'render_piece': render_piece, 'selected_faces': selected, 'opaque_texels': coverage})

data = bytearray()
for base in bases:
    for level in range(16):
        data.extend(255 if c == 255 else color.shades[level * 256 + c] for c in base)
(ROOT / 'wall-textures.bin').write_bytes(data)
(ROOT / 'wall_texture_bank.s').write_text('''.section .rodata.wall_texture_bank,"a",%progbits
.balign 4
.global wallTextureBank
.type wallTextureBank,%object
wallTextureBank:
.incbin "wall-textures.bin"
.size wallTextureBank, .-wallTextureBank
''')
(ROOT / 'wall_catalog.h').write_text(
    '#define WALL_PIECE_COUNT ' + str(len(native)) + '\n'
    '#define WALL_TEXTURE_COUNT ' + str(len(bases)) + '\n'
    'extern const u8 wallTextureBank[WALL_TEXTURE_COUNT][16][2560];\n'
    'static const u16 wallPieceFaces[WALL_PIECE_COUNT+1][2]={' + ','.join('{' + str(a) + ',' + str(b) + '}' for a, b in faces) + '};\n')

text = (ROOT / 'dungeon_map.h').read_text()
cells = list(map(int, re.search(r'dungeonCells\[6400\]=\{([^}]+)', text)[1].split(',')))
ids = list(map(int, re.search(r'dungeonPieces\[6400\]=\{([^}]+)', text)[1].split(',')))
used = Counter()
boundary_faces = 0
for i, c in enumerate(cells):
    if c == 1:
        continue
    x, z = i % 80, i // 80
    for dx, dz in [(-1, 0), (1, 0), (0, -1), (0, 1)]:
        xx, zz = x + dx, z + dz
        if 0 <= xx < 80 and 0 <= zz < 80 and cells[zz * 80 + xx] == 1:
            used[ids[i]] += 1
            boundary_faces += 1
assert len(faces) == 454 and max(ids) <= len(native)
assert all(0 <= k < len(bases) for pair in faces for k in pair)
assert all(255 not in bases[k] for pair in faces[1:] for k in pair)
assert len(data) == len(bases) * 16 * 2560
stats = {
    'source': 'All original L1 CEL/MIN pieces; material-aware reduced palette.',
    'native_piece_records': len(native),
    'pieces_with_vertical_surface': sum(any(rec['source_faces']) for rec in records),
    'unique_texture_faces': len(bases) - 1,
    'original_unique_faces': len(set(k for rec in records for k in rec['source_faces']) - {0}),
    'transparent_texture_slots': 1,
    'texture_bank_bytes': len(data),
    'current_map_boundary_piece_types': len(used),
    'current_map_boundary_faces': boundary_faces,
    'current_map_piece_counts': dict(sorted(used.items())),
    'no_vertical_surface_on_boundary': [piece for piece in sorted(used) if not any(records[piece-1]['source_faces'])],
    'foreground_cutaway_counterparts': cutaway_counterparts,
    'coverage': 'Every native face retained; render faces have original masonry backing to preserve existing solid boundary geometry. Known foreground cutaways use matching full wall families.',
    'limitation': 'Original materials on existing boundary planes; not reconstructed volumetric meshes. Single-sided pieces reuse their own face on the other axis. Ground-only solid cells retain masonry backing.',
    'sha256': hashlib.sha256(data).hexdigest(),
    'pieces': records,
}
(ROOT / 'wall-catalog-manifest.json').write_text(json.dumps(stats, indent=2))

# Exact ROM texture values, arranged for asset coverage review.
font = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf', 13)
sheet = Image.new('RGB', (5 * 144, ((len(used) + 4) // 5) * 188), (21, 21, 25))
draw = ImageDraw.Draw(sheet)
for n, piece in enumerate(sorted(used)):
    x, y = (n % 5) * 144, (n // 5) * 188
    for side in range(2):
        base = bases[faces[piece][side]]
        pixels = bytes(v for c in base for v in ((21, 21, 25) if c == 255 else color.rgb[c]))
        tex = Image.frombytes('RGB', (32, 80), pixels).resize((64, 160), Image.Resampling.NEAREST)
        sheet.paste(tex, (x + 4 + side * 66, y + 22))
    draw.text((x + 4, y + 3), 'Piece ' + str(piece), fill=(225, 225, 225), font=font)
sheet.save(ROOT / 'wall-catalog-current-map.png')
print(json.dumps({k: v for k, v in stats.items() if k != 'pieces'}))
