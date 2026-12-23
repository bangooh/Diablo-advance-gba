"""Pack the existing normalized reciprocal algorithm, exactly, into ROM.

The normal bank covers 256..131071. The native ROM stores 256..63999. Removing redundant town fence
billboards restored the full fast range after the combat-tier experiment.
Both preserve the same arithmetic.
Very near clipped faces and larger widths use the original fallback.
Other inputs keep the arithmetic fallback. No runtime RAM is used.
"""
from pathlib import Path
import hashlib, struct

def build(root, limit=131072):
    out = root / 'build'
    out.mkdir(exist_ok=True)
    assert 256 < limit <= 131072
    (out/'wall-reciprocal-limit.h').write_text(f'#define WALL_RECIPROCAL_LIMIT {limit}u\n')
    # The original table rounds to nearest, not toward zero.
    lut = [((1 << 24) + (256 + i)//2) // (256 + i) - 32768 for i in range(257)]
    values = []
    for d in range(256, limit):
        bits = d.bit_length() - 9
        w = d >> bits
        fraction = ((d << 8) >> bits) & 255
        a, b = lut[w-256:w-254]
        inverse = ((a+32768) << 8) - (a-b)*fraction
        values.append(inverse | (bits << 25))
    payload = struct.pack('<%dI' % len(values), *values)
    binary = out / 'wall-reciprocal.bin'
    if not binary.exists() or binary.read_bytes() != payload:
        binary.write_bytes(payload)
    asm = out / 'wall-reciprocal.s'
    asm.write_text('@ SHA256 '+hashlib.sha256(payload).hexdigest()+'\n'
                   '.section .rodata\n.balign 4\n.global wallReciprocalFast\n'
                   'wallReciprocalFast:\n.incbin "build/wall-reciprocal.bin"\n')
    return str(asm.relative_to(root))

if __name__ == '__main__':
    print(build(Path(__file__).resolve().parent))
