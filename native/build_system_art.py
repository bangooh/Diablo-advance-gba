"""Pack the supplied GBA port's UI source art for the shoulder-view bitmap renderer."""
import hashlib
import json
import re
import struct
import sys
from pathlib import Path

from PIL import Image

from build_monsters import mpyq, read_mpq

ROOT = Path(__file__).resolve().parent
archive = mpyq.MPQArchive(sys.argv[1], listfile=False)
sources = {}
nearest = Image.Resampling.NEAREST


def read(path):
    data = read_mpq(archive, path)
    sources[path] = hashlib.sha256(data).hexdigest()
    return data


def cel(data, frame, width, clipped=False):
    lo, hi = struct.unpack_from("<II", data, frame * 4)
    encoded = data[lo:hi]
    at = struct.unpack_from("<H", encoded)[0] if clipped else 0
    pixels = bytearray()
    while at < len(encoded):
        run = encoded[at]
        at += 1
        if run >= 128:
            pixels.extend(bytes(256 - run))
        else:
            assert at + run <= len(encoded)
            pixels.extend(encoded[at:at + run])
            at += run
    assert len(pixels) % width == 0
    return Image.frombytes("P", (width, len(pixels) // width), bytes(pixels)).transpose(Image.Transpose.FLIP_TOP_BOTTOM)


def rgb15(rgb):
    return sum((c >> 3) << (5 * i) for i, c in enumerate(rgb))


def remap(rgb, palette, allowed):
    return min(allowed, key=lambda i: sum((c - p) ** 2 for c, p in zip(rgb, palette[i])))


def rgb_image(data, frame, width, palette):
    im = cel(data, frame, width)
    im.putpalette(palette)
    return im.convert("RGB")


def colors(raw):
    return [tuple(raw[i:i + 3]) for i in range(0, len(raw), 3)]


def frame_border(image, w, h):
    out = Image.new("RGB", (w, h))
    for y in range(h):
        sy = y if h == 128 or y < 3 else 128-(h-y) if y >= h-3 else 3+(y-3)%122
        for x in range(w):
            if x >= 3 and x < w-3 and y >= 3 and y < h-3:
                continue
            sx = x if w == 120 or x < 3 else 120-(w-x) if x >= w-3 else 3+(x-3)%114
            out.putpixel((x, y), image.getpixel((sx, sy)))
    return out


def emit(name, values, ctype="u8"):
    out.append(f"static const {ctype} {name}[{len(values)}] = {{")
    for start in range(0, len(values), 32):
        out.append(",".join(map(str, values[start:start + 32])) + ",")
    out.append("};")


town = read(r"Levels\TownData\Town.PAL")
town_colors = colors(town)
l1 = read(r"Levels\L1Data\L1_1.PAL")
l1_colors = colors(l1)
allowed = [i for i in range(1, 256) if not 80 <= i < 96]
inv_lut = [0] + [remap(color, town_colors, allowed) for color in town_colors[1:]]
inv_black = remap((0, 0, 0), town_colors, allowed)
inv_gold = remap((255, 208, 80), town_colors, allowed)
inv_white = remap((255, 255, 255), town_colors, allowed)
inv_red = remap((240, 48, 32), town_colors, allowed)
inventories = []
for name in ("Inv", "Inv_rog", "Inv_Sor"):
    im = cel(read("Data\\Inv\\" + name + ".CEL"), 1, 320)
    assert im.size == (320, 352)
    inventories.append(im.resize((120, 128), nearest).point([inv_black] + inv_lut[1:]))

# Char / Quest / logo use the 32-color atlas and repeated frame edges of pack_ui127.py.
char = rgb_image(read(r"Data\Char.CEL"), 1, 320, town)
quest = rgb_image(read(r"Data\Quest.CEL"), 1, 320, town)
logo = rgb_image(read(r"Data\Diabsmal.CEL"), 1, 296, town)
patch = char.crop((18, 80, 50, 112))
character = Image.new("RGB", (224, 144))
for y in range(0, 144, 32):
    for x in range(0, 224, 32):
        character.paste(patch, (x, y))
quest = quest.resize((224, 144), nearest)
frame = quest.copy()
for y in range(8, 136):
    quest.paste(frame.crop((0, 16+y%8, 224, 17+y%8)), (0, y))
for y in range(144):
    for x in range(224):
        if x < 5 or x >= 219 or y < 5 or y >= 139:
            character.putpixel((x, y), quest.getpixel((x, y)))
menu = Image.new("RGB", (224, 144))
menu.paste(logo.resize((108, 36), Image.Resampling.LANCZOS), (58, 2))
atlas = Image.new("RGB", (224, 432))
for i, im in enumerate((character, quest, menu)):
    atlas.paste(im, (0, i*144))
panels = atlas.quantize(colors=32, dither=Image.Dither.NONE)
panel_colors = colors(panels.getpalette()[:96])

inventory_rgb = inventories[0].copy()
inventory_rgb.putpalette(town)
inventory_rgb = inventory_rgb.convert("RGB")
wide_frame = frame_border(inventory_rgb, 224, 144)
control_frame = frame_border(inventory_rgb, 120, 128)

# Fixed panel palette plus GBA port fonts and native item/art ramps.
shell_colors = [(0, 0, 0)] + panel_colors
def register(rgb):
    c = tuple(v & 248 for v in rgb)
    if c in shell_colors:
        return shell_colors.index(c)
    if len(shell_colors) < 256:
        shell_colors.append(c)
        return len(shell_colors)-1
    return remap(c, shell_colors, range(256))


white, gold, gray, action, edge, shadow, red = map(register, [
    (240, 240, 240), (248, 200, 80), (96, 96, 96), (224, 208, 160),
    (48, 40, 24), (40, 32, 24), (240, 48, 32),
])
def encode_image(im):
    lut = {c: register(c) for c in sorted(set(im.getdata()))}
    return bytes(lut[c] for c in im.getdata())


wide = encode_image(wide_frame)
control = bytes(remap(c, town_colors, allowed) for c in control_frame.getdata())
cursor_source = read(r"Data\PentSpn2.CEL")
cursor = []
for i in range(1, 9):
    im = cel(cursor_source, i, 12).resize((10, 10), nearest)
    cursor += [register(town_colors[p]) if p else 0 for p in im.getdata()]
font_path = ROOT / "reference/gba-ui/exocet-8x8-1bpp.bin"
font = list(font_path.read_bytes()[32*8:])
sources["GBA port Exocet bitmap"] = hashlib.sha256(font_path.read_bytes()).hexdigest()

cursor_ids = [4, 32, 39, 62, 102, 109, 96, 64, 118, 83]
cursor_sizes = [(28,28),(28,28),(28,28),(28,84),(56,84),(56,84),(56,56),(28,84),(56,84),(56,56)]
items_raw = read(r"Data\Inv\Objcurs.CEL")
icons = []
for id_, (w,h) in zip(cursor_ids, cursor_sizes):
    im = cel(items_raw, id_+12, w, True)
    assert im.size == (w,h)
    im = im.resize((round(w*120/320),round(h*128/352)),nearest).point(inv_lut)
    icons.append(im)

spell_ids = [0,1,2,3,4,5,6,7,8,9,28,13,12,18,16,14,18,19,11,20,15,21,23,24,25,22,26,29,37,38,39,42,41,40,10,36,30]
spell_raw = read(r"CtrlPan\SpelIcon.CEL")
spell_art = []
spell_icons = [cel(spell_raw, frame or 27, 56).resize((22,22), nearest) for frame in spell_ids]
texture_ramp = [register(l1_colors[176+i]) for i in (1,5,9,13)]
for im in spell_icons:
    boxed = Image.new("P",(24,24),edge)
    raster = []
    for pixel in im.getdata():
        if 160<=pixel<176 or 192<=pixel<224:
            raster.append(texture_ramp[min(3,(pixel%16)//4)])
        elif 144<=pixel<147:
            raster.append(texture_ramp[(1+2*(pixel-144))//4])
        else:
            raster.append(register(l1_colors[pixel]))
    boxed.paste(Image.frombytes("P",im.size,bytes(raster)),(1,1))
    spell_art.extend(boxed.getdata())

# Ground CELs retain source frame count and their shared feet/bottom anchor.
world = [tuple((v>>shift&31)*8 for shift in (0,5,10)) for v in map(int,re.search(r'palette\[.*?\]\s*=\s*\{([^}]+)',(ROOT/'assets.h').read_text(),re.S)[1].split(','))]
ground_lut = [255]+[remap(c,world,range(len(world))) for c in l1_colors[1:]]
ground_frames, ground_clips, ground_art = [], [], []
for name in ("GoldFlip","FBttle","FBttleDB","SwrdFlip","Bow","Staff","Scroll"):
    raw = read("Items\\"+name+".CEL")
    count, = struct.unpack_from("<I",raw)
    ground_clips.append((len(ground_frames),count))
    for frame in range(1,count+1):
        im = cel(raw,frame,96,True)
        bounds = im.getbbox()
        if bounds is None:
            ground_frames.append((len(ground_art),0,0,0,0))
            continue
        x,y,xx,yy = bounds
        crop = im.crop(bounds).point(ground_lut)
        ground_frames.append((len(ground_art),crop.width,crop.height,48-x,im.height-y))
        ground_art.extend(crop.getdata())

out = ["/* Generated by build_system_art.py from the existing GBA port and supplied asset archive. */",
       f"enum {{ UI_WHITE={white}, UI_GOLD={gold}, UI_GRAY={gray}, UI_ACTION={action}, UI_EDGE={edge}, UI_SHADOW={shadow}, UI_RED={red},",
       f" INV_BLACK={inv_black}, INV_GOLD={inv_gold}, INV_WHITE={inv_white}, INV_RED={inv_red} }};"]
emit("systemPalette", [rgb15(c) for c in shell_colors]+[0]*(256-len(shell_colors)), "u16")
emit("inventoryPalette", [rgb15(c) for c in town_colors], "u16")
emit("uiPanels", bytes(i+1 for i in panels.getdata()))
emit("uiInventory", b"".join(i.tobytes() for i in inventories))
emit("uiWideFrame", wide)
emit("uiControlFrame", control)
emit("uiCursor", cursor)
emit("uiFont", font)
emit("uiSpellIcons", spell_art)
icon_at = 0
out.append("typedef struct { unsigned offset; u8 w,h; } SystemIcon;")
out.append("static const SystemIcon uiIcons[] = {")
for im in icons:
    out.append(f"{{{icon_at},{im.width},{im.height}}},")
    icon_at += im.width*im.height
out.append("};")
emit("uiItems",b"".join(i.tobytes() for i in icons))
out.append("typedef struct { unsigned offset; u8 w,h; signed char ax; u8 ay; } GroundArt;")
out.append("static const GroundArt uiGroundFrames[] = {")
out.extend("{"+",".join(map(str,row))+"}," for row in ground_frames)
out.append("};")
out.append("static const HeroClip uiGroundClips[] = {"+",".join("{%d,%d}" % pair for pair in ground_clips)+"};")
emit("uiGroundPixels",ground_art)
(ROOT/"system_art.h").write_text("\n".join(out)+"\n")
(ROOT/"system-art-manifest.json").write_text(json.dumps({"inputs":sources,"panel_size":[224,144],
    "inventory_size":[120,128],"spell_icons":len(spell_ids),"ground_frames":len(ground_frames)},indent=2)+"\n")
