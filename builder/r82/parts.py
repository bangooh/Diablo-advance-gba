"""Generate R82 actor sections independently of earlier cartridge images."""
from pathlib import Path
import argparse, struct, tempfile
from title80 import title_section
from build import compile_hooks
from bank import ROOT, codec, king_data, impact_data
import sys
sys.path.append(str(ROOT / "builder"))
from editions import verify_mpq

def palette():
    # R45 world correction, applied before the R82 MPQ colour matching.
    header = (ROOT/'recovery/renderer/palette.h').read_text()
    raw = header.split('{', 1)[1].split('}', 1)[0].split(',')
    result = []
    for value in map(int, raw[:168]):
        r, g, b = ((value >> shift) & 31 for shift in (0, 5, 10))
        if b > max(r, g):
            if b >= 18 and b - max(r, g) >= 8:
                g = b = (g + b) // 2
            elif b >= min(r, g) + 2 or b <= 4:
                r = g = b = (3*r + 6*g + b + 5) // 10
        result.append(r + 32*g + 1024*b)
    return result

def generate(mpq, dest):
    colors = palette()
    with tempfile.TemporaryDirectory() as td:
        tmp = Path(td)
        hooks, symbols = compile_hooks(tmp)
        check = codec(tmp)
        frames, indices = king_data(colors, mpq, check)
        hits = impact_data(colors, mpq, check)
    dest.mkdir()
    base, code, hook, branch = title_section()
    (dest/'title.bin').write_bytes(code)
    (dest/'title-hook.bin').write_bytes(struct.pack('<III', base, hook, branch))
    (dest/'actors.bin').write_bytes(hooks)
    (dest/'actors.sym').write_text(''.join(f'{symbols[k]:08x} {k}\n' for k in ('player','kingLight','warm','town','battle')))
    (dest/'world.bin').write_bytes(struct.pack('<168H', *colors))
    (dest/'hits.bin').write_bytes(hits)
    (dest/'king-palette.bin').write_bytes(indices)
    with (dest/'king.bin').open('xb') as out:
        for i, (blob, meta) in sorted(frames.items()):
            out.write(struct.pack('<IHHHhhhh', i, len(blob), *meta))
            out.write(blob)

if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('mpq', type=Path)
    p.add_argument('dest', type=Path)
    a = p.parse_args()
    verify_mpq(a.mpq)
    generate(a.mpq, a.dest)
