"""Read-only comparison of generated sections against a separately supplied R82."""
from pathlib import Path
import argparse
import hashlib
import json
import re
import struct

TARGET = 'bc0b63c0dc58369dfdecb371e1d1d29c82e8a9c3d3bcbeeb9a314477dead88bf'
ROOT = Path(__file__).resolve().parents[1]
BASE = 0x71ba78

def compare(folder, reference):
    image = reference.read_bytes()
    if hashlib.sha256(image).hexdigest() != TARGET:
        raise ValueError('Not the verified R82 image')
    spans = set()
    def match(pos, data):
        if not data or image[pos:pos+len(data)] != data:
            raise ValueError(f'Section mismatch at {pos:#x}')
        spans.add((pos, pos+len(data)))
    d = folder/'actors'
    for name, pos in [('actors', BASE), ('world', 0x8f0d0), ('hits', BASE+4096),
                      ('king-palette', 1081524)]:
        match(pos, (d/(name+'.bin')).read_bytes())
    base, hook, branch = struct.unpack('<III', (d/'title-hook.bin').read_bytes())
    match(base, (d/'title.bin').read_bytes())
    match(hook, struct.pack('<I', branch))
    with (d/'king.bin').open('rb') as f:
        for i in range(10224, 10688):
            index, size = struct.unpack('<IH', f.read(6))
            if index != i:
                raise ValueError('Unexpected King frame order')
            pos = 0xb89e4 + i*16
            match(pos+4, f.read(12))
            match(0xfbc64+i*2, struct.pack('<H', size | 32768))
            offset, = struct.unpack_from('<I', image, pos)
            blob = f.read(size)
            if len(blob) != size:
                raise ValueError('Incomplete frame')
            match(BASE + offset, blob)
        if f.read(1):
            raise ValueError('Trailing frame data')
    slots = json.loads((ROOT/'builder/slots.json').read_text())
    for offset, _, name, length, digest in slots:
        data = (folder/'audio'/f'{offset:08x}.bin').read_bytes()
        if len(data) != length or hashlib.sha256(data).hexdigest() != digest:
            raise ValueError('Bad audio slot ' + name)
        match(offset, data)
    match(22279640, (folder/'floor-light.bin').read_bytes())
    match(22290056, (folder/'fireflight-pixels.bin').read_bytes())
    ui = folder/'system_art.h'
    if ui.exists():
        header = ui.read_text()
        for name, offset, count, fmt in (
            ('uiFont', 2482426, 768, 'B'), ('inventoryPalette', 2619664, 256, 'H'), ('uiPanels', 2638660, 96768, 'B'),
            ('uiCursor', 2622316, 800, 'B'), ('uiSpellIcons', 2460411, 21312, 'B'),
            ('uiGroundPixels', 2126128, 49777, 'B')):
            body = re.search(r'\b'+name+r'\[\d+\] = \{([^}]+)', header)[1]
            match(offset, struct.pack(f'<{count}{fmt}', *map(int, re.findall(r'\d+', body))))
        print('PASS: font, inventory palette, panels, cursor, spells and ground items')
    total = end = 0
    for start, stop in sorted(spans):
        total += max(0, stop-max(end, start))
        end = max(stop, end)
    print(f'PASS: {len(slots)} audio slots, 464 King frames, hit bank, title, hooks, palettes, floor light, firebolt')
    print(f'{total:,} distinct bytes compared out of {len(image):,}. This is not a full build.')

if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('components', type=Path)
    p.add_argument('reference', type=Path)
    args = p.parse_args()
    compare(args.components, args.reference)
