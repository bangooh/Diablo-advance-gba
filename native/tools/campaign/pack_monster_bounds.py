"""Append offline row bounds to fast monolithic frames; keep strips unchanged.

Run after pack_monster_strips. Promote profiled slow live animation families.
LZ11 removes long transparent runs with fewer
tokens than LZ10. No source pixels, frame timing or dimensions are changed.
"""
from pathlib import Path
import ctypes, hashlib, json, re, struct, subprocess, zlib

R = Path(__file__).resolve().parents[2]
hp = R / 'campaign/monster_assets.h'
bp = R / 'campaign/monster-pixels.bin'
rp = R / 'campaign/monster-bounds.json'
h, bank = hp.read_text(), bp.read_bytes()
before = hashlib.sha256(bank).hexdigest()
if rp.exists() and json.loads(rp.read_text()).get('output_sha256') == before:
    print('Embedded monster bounds already current')
    raise SystemExit
frames = [list(map(int, re.findall(r'-?\d+', s))) for s in re.findall(r'\{([^{}]+)\}', h.split('monsterFrames[]={')[1].split('};')[0])]
sizes = list(map(int, re.search(r'campaignFrameBytes\[\]=\{([^}]+)', h)[1].split(',')))
subprocess.run(['cc', '-shared', '-fPIC', '-O3', str(R/'tools/campaign/lz77.c'), str(R/'tools/campaign/lz11.c'), str(R/'campaign/fast_decode.c'), '-o', str(R/'build/bounds-codec.so')], check=True)
lib = ctypes.CDLL(str(R/'build/bounds-codec.so'))
decode = lib.campaignFastDecode
decode.argtypes = [ctypes.c_void_p, ctypes.c_uint, ctypes.c_void_p, ctypes.c_uint]
encoders = [lib.campaign_lz77, lib.campaign_lz11]
for f in encoders:
    f.argtypes = [ctypes.c_void_p, ctypes.c_uint, ctypes.c_void_p]
buf = ctypes.create_string_buffer(50000)
payload, moved, chunks = bytearray(), {}, {}
converted = 0
promote = set()
# Native 8F/11F profiles expose slow live poses in these shared art families.
# Promote full live animation sets, including frames shared by other variants.
for kind, line in enumerate(h.split('monsterTypes[]={')[1].split('};')[0].splitlines()):
    if kind not in (45, 48, 73, 62, 74):
        continue
    for action, (a, count, _) in enumerate(re.findall(r'\{(\d+),(\d+),(\d+)\}', line)):
        if action == 4:
            continue
        for i in range(int(a), int(a)+8*int(count)):
            if sizes[i] and not sizes[i] & 32768:
                promote.add(frames[i][0])

def append(data):
    while len(payload) & 3:
        payload.append(0)
    offset = len(payload)
    payload.extend(data)
    return offset

for frame, n in zip(frames, sizes):
    off, w, height = frame[:3]
    if off in moved:
        continue
    if not n:
        table = bytearray()
        for y in range(0, height, 32):
            bo, bn, rows = struct.unpack_from('<IHH', bank, off + y//32*8)
            if bo not in chunks:
                chunks[bo] = append(bank[bo:bo+(bn & 32767)])
            table.extend(struct.pack('<IHH', chunks[bo], bn, rows))
        moved[off] = (append(table), 0)
    elif n & 32768 or off in promote:
        source = bank[off:off+(n & 32767)]
        if n & 32768:
            dest = ctypes.create_string_buffer(w*height)
            assert decode(dest, w*height, source, len(source)) == 0
            raw = dest.raw
        else:
            raw = zlib.decompress(source, -15)
            assert len(raw) == w*height
        packed = bytearray(raw)
        packed.extend(bytes(len(packed) & 1))
        for y in range(height):
            row = raw[y*w:(y+1)*w]
            live = [x for x, v in enumerate(row) if v != 255]
            lo, hi = (live[0], live[-1]+1) if live else (w, w)
            packed.extend(struct.pack('<H', lo | hi << 8))
        assert len(packed) <= 38400
        choices = []
        for encode in encoders:
            count = encode(bytes(packed), len(packed), buf)
            choices.append(buf.raw[:count])
        result = min(choices, key=len)
        assert len(result) < 32768
        moved[off] = (append(result), len(result) | 32768)
        converted += 1
    else:
        moved[off] = (append(bank[off:off+n]), n)
new_sizes = []
for frame in frames:
    frame[0], n = moved[frame[0]]
    new_sizes.append(n)
h = re.sub(r'(monsterFrames\[\]=\{).*?(\};)', lambda m: m[1]+','.join('{'+','.join(map(str, x))+'}' for x in frames)+m[2], h, count=1, flags=re.S)
h = re.sub(r'(campaignFrameBytes\[\]=\{).*?(\};)', lambda m: m[1]+','.join(map(str, new_sizes))+m[2], h, count=1, flags=re.S)
assert len(payload)-len(bank) <= 950000, "Preserve 32 MiB ROM headroom"
report = dict(promoted_sources=len(promote), embedded_fast_bounds=True, converted_sources=converted, before=len(bank), after=len(payload), input_sha256=before, output_sha256=hashlib.sha256(payload).hexdigest())
hp.write_text(h)
bp.write_bytes(payload)
rp.write_text(json.dumps(report, indent=2)+'\n')
cp = R/'campaign/monster-catalog.json'
catalog = json.loads(cp.read_text())
catalog.update(bytes=len(payload), sha256=report['output_sha256'])
cp.write_text(json.dumps(catalog, indent=2)+'\n')
print(report)
