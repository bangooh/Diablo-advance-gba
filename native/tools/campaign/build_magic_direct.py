"""Mark raw spell frames whose visible bytes already equal shade zero.

Only row-trimmed frames can qualify. In hardware mode a visible index 0 has
to be translated to opaque black. An unverified frame uses the normal LUT.
"""
from pathlib import Path
import re
import struct


def build(root: Path):
    shade = (root / "shades.h").read_text().split("=", 1)[1]
    base = list(map(int, re.findall(r"\d+", shade)))[:256]
    assert len(base) == 256
    keep = {i for i, c in enumerate(base) if i == c and c != 0}
    keep.add(255)  # colour key, skipped before lookup
    header = (root / "build/hot_magic_codec.h").read_text()

    def numbers(name):
        body = header.split(name + "[]", 1)[1].split("{", 1)[1].split("}", 1)[0]
        return list(map(int, re.findall(r"\d+", body)))

    offsets = numbers("campaignMagicOffsets")
    sizes = numbers("campaignMagicSizes")
    bounds = numbers("campaignMagicBounds")
    bank = (root / "build/hot-magic.bin").read_bytes()
    frames = (root / "magic_assets.h").read_text().split("MagicFrame magicFrames[]", 1)[1].split("};", 1)[0]
    frames = re.findall(r"\{(\d+),(\d+),(\d+),", frames)
    assert len(frames) == len(sizes) == len(offsets)
    assert max(int(w) for _,w,_ in frames)<150
    starts = [0]*len(sizes)
    flags = bytearray([0])
    solid = bytearray(len(bounds))
    for i, frame in enumerate(frames):
        if sizes[i]:
            continue
        first, width, height = map(int, frame)
        start = offsets[i]
        rows = struct.unpack_from(f"<{height}H", bank, start)
        for y, pos in enumerate(rows):
            limits = bounds[first + y]
            lo, hi = limits & 255, limits >> 8
            if lo >= hi:
                continue
            assert hi <= width and start + pos + hi - lo <= len(bank)
            solid[first+y] = 255 not in bank[start+pos:start+pos+hi-lo]
            if not keep.issuperset(bank[start + pos:start + pos + hi - lo]):
                break
        else:
            starts[i] = len(flags)
            flags.extend(solid[first:first+height])
    assert len(flags)<65536
    (root / "build/magic-direct.h").write_text(
        "static const u8 solidMagicRows[]={" + ",".join(map(str,flags)) + "};\n"
        "static const u16 directMagicStart[]={" + ",".join(map(str, starts)) + "};\n"
    )

    src=(root/"magic_assets.h").read_text()
    def records(key):
        return [tuple(map(int,re.findall(r'-?\d+',s))) for s in re.findall(r'\{([^{}]+)\}',src.split(key+'[]={')[1].split('};')[0])]
    first,n,dirs=records('magicClips')[int(re.search(r'#define ART_INFERNO (\d+)',src)[1])]
    poses=records('magicFrames')[first:first+n]
    assert n==20 and dirs==1 and len({f[1:] for f in poses})==1

    # Check that every visible source texel of an earlier pose is also
    # opaque in the later pose.
    masks=[]
    for i,(base,w,h,ax,ay) in enumerate(poses,first):
        assert sizes[i]==0
        start=offsets[i]
        pose=[]
        for j,off in enumerate(struct.unpack_from(f'<{h}H',bank,start)):
            b=bounds[base+j]
            lo,hi=b&255,b>>8
            row=bank[start+off:start+off+max(0,hi-lo)]
            pose.append(sum(1<<(lo+x) for x,color in enumerate(row) if color!=255))
        masks.append(pose)

    table=[sum(1<<i for i,top in enumerate(masks) if all(not a&~b for a,b in zip(bottom,top))) for bottom in masks]
    with (root/'build/magic-direct.h').open('a') as f:
        f.write('static const u32 coveredByFlame[20]={'+','.join(str(x)+'u' for x in table)+'};\n')
