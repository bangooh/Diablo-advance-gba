"""Remap original terrain indices only: no resampling or geometry changes."""
from pathlib import Path
import re
import json

ROOT = Path(__file__).resolve().parent

def array(path, name):
    text = path.read_text()
    match = re.search(r'\b' + name + r'((?:\[\d+\])+)\s*=\s*(\{.*?\});', text, re.S)
    dims = list(map(int, re.findall(r'\d+', match[1])))
    values = list(map(int, re.findall(r'\d+', match[2])))
    length = 1
    for size in dims:
        length *= size
    if name == 'palette' and len(values) < length:
        # C zero-initializes reserved HUD entries; runtime installs that palette.
        values += [0] * (length - len(values))
    assert len(values) == length, (name, len(values), dims)
    return dims, values

_, palette = array(ROOT / 'assets.h', 'palette')
rgb = [((c & 31) * 8, ((c >> 5) & 31) * 8, ((c >> 10) & 31) * 8) for c in palette]
_, shades = array(ROOT / 'shades.h', 'shades')

def nearest(target, ramp):
    return min(ramp, key=lambda i: sum((rgb[i][k] - target[k]) ** 2 for k in range(3)))

def remap(index, context):
    if index == 0:
        return 0
    r, g, b = rgb[index]
    luma = .2126 * r + .7152 * g + .0722 * b
    if context == 'floor':
        material = 'stone' if b >= r + 8 and b >= g else 'floor'
    elif context == 'door':
        material = 'wood' if r >= b + 8 and r >= g + 8 else 'stone'
    else:
        material = 'stone'
    if material == 'stone':
        if luma < 28:
            return 130
        # Cool original masonry hue; compress broad contrast around dark slate.
        value = 64 + (luma - 75) * .45
        return nearest((value, value, value + 16), [104, 93, 79, 71, 60])
    if material == 'wood':
        value = 48 + (luma - 45) * .45
        return nearest((value, value - 8, value - 16), [132, 128, 106, 100])
    if luma < 28:
        return 129
    # Retain the warmer floor family, with subdued surface flecks/highlights.
    target = tuple(center + (original - center) * .45 for original, center in zip((r, g, b), (67, 62, 54)))
    return nearest(target, [105, 103, 97, 3, 4])

def format_array(name, dims, values):
    def nested(data, shape):
        if len(shape) == 1:
            return '{' + ','.join(map(str, data)) + '}'
        stride = len(data) // shape[0]
        return '{' + ','.join(nested(data[i * stride:(i + 1) * stride], shape[1:]) for i in range(shape[0])) + '}'
    return 'static const u8 ' + name + ''.join('[' + str(n) + ']' for n in dims) + '=' + nested(values, dims) + ';\n'

stats = {}
def simplify(name, originals, context):
    converted = [remap(c, context) for c in originals]
    stats[name] = {'original_colors': len(set(originals)), 'reduced_colors': len(set(converted))}
    return converted

dims, floors = array(ROOT / 'original/floor_assets.h', 'original_floor')
floors = simplify('common_floor', floors, 'floor')
(ROOT / 'floor_assets.h').write_text(format_array('original_floor', dims, floors))

dims, special = array(ROOT / 'original/terrain_assets.h', 'specialFloor')
base = [special[(i * 16) * 1024 + p] for i in range(dims[0]) for p in range(1024)]
base = simplify('special_ground_34_variants', base, 'floor')
lit = [shades[level * 256 + base[i * 1024 + p]] for i in range(dims[0]) for level in range(16) for p in range(1024)]
text = format_array('specialFloor', dims, lit)
wdims, low_walls = array(ROOT / 'original/terrain_assets.h', 'wallTextures')
low_walls = [remap(c, 'stone' if i < 1024 else 'door') for i, c in enumerate(low_walls)]
text += format_array('wallTextures', wdims, low_walls)
(ROOT / 'terrain_assets.h').write_text(text)

dims, walls = array(ROOT / 'original/native_wall_assets.h', 'litWalls')
lit = []
for material, context in enumerate(['stone', 'door']):
    base = walls[material * 16 * 2560:material * 16 * 2560 + 2560]
    base = simplify(context, base, context)
    lit.extend(shades[level * 256 + c] for level in range(16) for c in base)
(ROOT / 'native_wall_assets.h').write_text(format_array('litWalls', dims, lit))

(ROOT / 'texture-manifest.json').write_text(json.dumps({
    'source': 'Original MPQ-derived assets from wall-native-preview; no generated atlas.',
    'operation': 'Material-aware palette remap and contrast compression only; pixel positions and UV coverage unchanged.',
    'counts': stats,
    'retained': '4 common floor variants, 34 special ground variants, original stone/door faces, 16 lighting levels.',
    'unchanged': 'Geometry, map, camera, actor art, global palette, lighting falloff, HUD and runtime renderer.',
    'scope': 'Current imported level-1 terrain only; screenshot fixture with idle frame zero.',
}, indent=2))
print(json.dumps(stats))
