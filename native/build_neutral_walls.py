"""Build one direction-neutral wall texture per wall family in the compact L1 bank."""
from collections import Counter
from functools import lru_cache
from hashlib import sha256
from math import sqrt
from pathlib import Path
import json
import re


ROOT = Path(__file__).resolve().parent
WIDTH, HEIGHT, LEVELS = 32, 80, 16
PIXELS = WIDTH * HEIGHT
STRIDE = LEVELS * PIXELS
STYLE = 'neutral-wall-v1'


def values(file, name):
    text = (ROOT / file).read_text()
    array = re.search(rf'\b{name}(?:\[\d+\])+\s*=\s*\{{(.*?)\}};', text, re.S)[1]
    return [int(value) for value in re.findall(r'\d+', array)]


def luminance(rgb):
    r, g, b = rgb
    return (54 * r + 183 * g + 19 * b) / 256


def correlation(left, right):
    xmean, ymean = sum(left) / PIXELS, sum(right) / PIXELS
    x = [value - xmean for value in left]
    y = [value - ymean for value in right]
    variance = sum(value * value for value in x) * sum(value * value for value in y)
    return sum(a * b for a, b in zip(x, y)) / sqrt(variance) if variance else 0.0


def mirror(texture):
    return b''.join(texture[y * WIDTH:(y + 1) * WIDTH][::-1] for y in range(HEIGHT))


def main():
    path = ROOT / 'terrain-bank-manifest.json'
    metadata = json.loads(path.read_text())
    bank_path = ROOT / 'wall-textures.bin'
    bank = bank_path.read_bytes()
    header_path = ROOT / 'wall_catalog.h'
    header = header_path.read_text()
    assert sha256(bank).hexdigest() == metadata['sha256']
    if metadata.get('wall_style') == STYLE:
        assert 'wallPieceTexture[' in header and len(bank) == metadata['textures'] * STRIDE
        print(f"Verified {metadata['textures'] - 1} neutral wall textures")
        return

    palette = [tuple(((color >> shift) & 31) * 8 for shift in (0, 5, 10))
               for color in values('assets.h', 'palette')]
    shades = values('shades.h', 'shades')
    pairs = [tuple(map(int, entry)) for entry in re.findall(r'\{(\d+),(\d+)\}', header)]
    assert len(pairs) == 454 and len(bank) == metadata['textures'] * STRIDE
    base = [bank[i:i + PIXELS] for i in range(0, len(bank), STRIDE)]
    assert base[0] == bytes([255]) * PIXELS

    @lru_cache(maxsize=None)
    def closest(rgb):
        return min(range(len(palette)), key=lambda index: sum(
            (component - original) ** 2 for component, original in zip(rgb, palette[index])))

    def offset_light(texture, offsets):
        return bytes(closest(tuple(max(0, min(248, value + offsets[x % WIDTH]))
                                   for value in palette[index]))
                     for x, index in enumerate(texture))

    def balance_masonry(texture):
        means = [sum(luminance(palette[texture[y * WIDTH + x]]) for y in range(HEIGHT)) / HEIGHT
                 for x in range(WIDTH)]
        broad = []
        for x in range(WIDTH):
            window = means[max(0, x - 3):x + 4]
            broad.append(sum(window) / len(window))
        return offset_light(texture, [round((broad[-1-x] - broad[x]) / 2) for x in range(WIDTH)])

    def neutral(left, right):
        if not right or left == right:
            return base[left], 'single face'
        a, b = base[left], base[right]
        assert 255 not in a and 255 not in b
        luma_a = [luminance(palette[index]) for index in a]
        luma_b = [luminance(palette[index]) for index in b]
        mirrored = mirror(b)
        direct = correlation(luma_a, luma_b)
        flipped = correlation(luma_a, [luminance(palette[index]) for index in mirrored])
        if flipped > direct + 0.08:
            b = mirrored
        # The two native masonry halves supply the neutral base on both axes.
        # Other pairs with distinct relief share lighting but retain one sharp
        # silhouette, so unrelated arches are never superimposed.
        if (left, right) == (2, 3) or max(direct, flipped) >= 0.62:
            midpoint = bytes(closest(tuple((x + y + 1) // 2 for x, y in zip(palette[i], palette[j])))
                             for i, j in zip(a, b))
            if (left, right) == (2, 3):
                midpoint = balance_masonry(midpoint)
            return midpoint, 'aligned midpoint'
        delta = round((sum(luma_b) - sum(luma_a)) / (2 * PIXELS))
        return offset_light(a, [delta] * WIDTH), 'shared lighting, one relief'

    # The straight-wall exports use two lighting variants of the main masonry
    # family. All of those pieces share its midpoint after reprojection.
    common_masonry = {(2, 2), (3, 3), (2, 3), (3, 2)}
    textures = [base[0]]
    texture_ids = {base[0]: 0}
    families = {(0, 0): 0}
    methods = Counter()
    mapping = []
    for pair in pairs:
        if pair in common_masonry:
            pair = (2, 3)
        elif pair[0] == 0 and pair[1]:
            pair = (pair[1], 0)
        if pair not in families:
            texture, method = neutral(*pair)
            assert 255 not in texture
            if texture not in texture_ids:
                texture_ids[texture] = len(textures)
                textures.append(texture)
            families[pair] = texture_ids[texture]
            methods[method] += 1
        mapping.append(families[pair])
    assert len(textures) <= len(base)

    result = bytearray()
    for texture in textures:
        for level in range(LEVELS):
            result.extend(255 if index == 255 else shades[level * 256 + index] for index in texture)
    bank_path.write_bytes(result)
    header_path.write_text(
        '#define WALL_PIECE_COUNT 453\n'
        f'#define WALL_TEXTURE_COUNT {len(textures)}\n'
        'extern const u8 wallTextureBank[WALL_TEXTURE_COUNT][16][2560];\n'
        'static const u16 wallPieceTexture[WALL_PIECE_COUNT+1]={' + ','.join(map(str, mapping)) + '};\n')
    metadata.update(wall_style=STYLE, neutral_input_sha256=metadata['sha256'],
                    textures=len(textures), bytes=len(result), sha256=sha256(result).hexdigest(),
                    methods=dict(methods), neutral_families={f'{a},{b}': value for (a,b), value in families.items()},
                    note='One direction-neutral texture per wall family; door textures use their own bank.')
    path.write_text(json.dumps(metadata, indent=2)+'\n')
    print(f'Neutral walls: {len(textures)-1} opaque textures, {dict(methods)}')


if __name__ == '__main__':
    main()
