"""Extract L1 door leaves and subtract them from the original masonry arches.

Original CEL1/2 match the baked closed MIN door pixels exactly. The original
opening states are 43/44 -> 392/393 and 45/46 -> 394/395; they include an
isometric foreground cutaway. Our rotating camera retains the complete arch
from the closed state and draws CEL3/4 on an opened perpendicular leaf plane.
The unsheared two-piece arch keeps its 64:96 ratio in world geometry. No invented
stone/wood pattern is used. Palette and wall height follow v0.16.
"""
from pathlib import Path
import struct, json, hashlib
from PIL import Image, ImageDraw
from extract_assets import pieces
import reduce_original_colors as color

ROOT = Path(__file__).resolve().parent
data = (ROOT / 'l1doors.cel').read_bytes()
count = struct.unpack_from('<I', data)[0]
offsets = struct.unpack_from('<5I', data, 4)
assert count == 4
leaves = []
for start, end in zip(offsets, offsets[1:]):
    frame = data[start:end]
    at = struct.unpack_from('<H', frame)[0]
    pixels = []
    while at < len(frame):
        n = frame[at]; at += 1
        if n >= 128:
            pixels.extend([0] * (256 - n))
        else:
            pixels.extend(frame[at:at+n]); at += n
    assert len(pixels) == 64 * 160
    leaves.append(Image.frombytes('P', (64,160), bytes(pixels)).transpose(Image.Transpose.FLIP_TOP_BOTTOM))
native = pieces((ROOT / 'L1.CEL').read_bytes(), (ROOT / 'L1.MIN').read_bytes())
pal = (ROOT / 'L1.PAL').read_bytes()
lut = [min(range(168), key=lambda j: sum((color.rgb[j][k]-pal[i*3+k])**2 for k in range(3))) for i in range(256)]
remapped = [color.remap(c, 'door') for c in lut]
bases = []
matches = []
for orientation, pair in enumerate(((44,43),(45,46))):
    composite = Image.new('P',(96,176))
    positions = ((0,16),(32,0)) if orientation == 0 else ((0,0),(32,16))
    for piece, position in zip(pair, positions):
        im = native[piece-1]
        mask = Image.frombytes('L',im.size,bytes(255 if c else 0 for c in im.tobytes()))
        composite.paste(im,position,mask)
    closed = Image.new('P', (64,96))
    frame = Image.new('P', (64,96))
    match = total = 0
    for v in range(96):
        for u in range(64):
            xy = (u,78-u//2+v) if orientation == 0 else (32+u,47+u//2+v)
            c = composite.getpixel(xy)
            ly = 62-u//2+v if orientation == 0 else 31+u//2+v
            leaf = leaves[orientation].getpixel((u,ly)) if 0 <= ly < 160 else 0
            if leaf:
                total += 1
                match += c == leaf
            # The isometric sprite footprint has empty lower corners. Back
            # only those exterior gaps with the same native wall material;
            # the door opening itself remains genuinely transparent.
            if not c:
                s=u%32; fy=min(v,79)
                xy=(s,62-s//2+fy) if orientation==0 else (32+s,47+s//2+fy)
                c=native[2 if orientation==0 else 5].getpixel(xy)
            closed.putpixel((u,v), c)
            frame.putpixel((u,v), 0 if leaf else c)
    assert match == total, (orientation,match,total)
    matches.append({'orientation':orientation,'matching_leaf_pixels':match})
    # Material storage is 32x80; world geometry restores the native 64:96 ratio.
    for im in (closed,frame):
        small = im.resize((32,80),Image.Resampling.NEAREST)
        bases.append(bytes(remapped[c] if c else 255 for c in small.tobytes()))
    opened = Image.new('P',(32,96))
    for v in range(96):
        for u in range(32):
            sx = u + (18 if orientation == 0 else 15)
            sy = 17+sx//2+v if orientation == 0 else 48-sx//2+v
            c = leaves[orientation+2].getpixel((sx,sy)) if 0 <= sy < 160 else 0
            opened.putpixel((u,v),c)
    small=opened.resize((32,80),Image.Resampling.NEAREST)
    bases.append(bytes(remapped[c] if c else 255 for c in small.tobytes()))
bank = bytes(255 if c == 255 else color.shades[level*256+c] for base in bases for level in range(16) for c in base)
(ROOT/'door-textures.bin').write_bytes(bank)
(ROOT/'door_texture_bank.s').write_text('.section .rodata.door_texture_bank,"a",%progbits\n.balign 4\n.global doorTextureBank\n.type doorTextureBank,%object\ndoorTextureBank:\n.incbin "door-textures.bin"\n.size doorTextureBank, .-doorTextureBank\n')
(ROOT/'door_assets.h').write_text('/* Per orientation: closed arch+leaf, arch without leaf, opened CEL leaf. */\nextern const u8 doorTextureBank[6][16][2560];\n')
sheet=Image.new('RGB',(6*140,196),(22,22,27));draw=ImageDraw.Draw(sheet)
for i,base in enumerate(bases):
    im=Image.frombytes('RGB',(32,80),bytes(v for c in base for v in ((22,22,27) if c==255 else color.rgb[c])))
    sheet.paste(im.resize((64,160),Image.Resampling.NEAREST),(i*140+36,28))
    draw.text((i*140+6,6),['L closed','L frame','L open leaf','R closed','R frame','R open leaf'][i],fill='white')
sheet.save(ROOT/'door-assets-review.png')
manifest={'source':'DIABDAT.MPQ: objects/l1doors.cel; levels/l1data/L1.CEL and L1.MIN',
 'original_code':'https://github.com/diasurgical/devilution/blob/master/Source/objects.cpp',
 'native_states':{'left':[43,44,392,393],'right':[45,46,394,395]},'cel_closed_frames':[1,2],'cel_open_frames':[3,4],
 'pixel_identity':matches,'sha256_cel':hashlib.sha256(data).hexdigest(),
 'adaptation':'Two native arch halves retain a 64:96 world ratio, at 384x576 units (6 world units per native pixel). The arch remains centered on the existing door cell. Frame is retained instead of the original fixed-camera cutaway. Open CEL art is reprojected on a perpendicular leaf plane.',
 'texture_bytes':len(bank),'sha256_textures':hashlib.sha256(bank).hexdigest()}
(ROOT/'door-manifest.json').write_text(json.dumps(manifest,indent=2))
print(json.dumps(manifest))
