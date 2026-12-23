"""Pack original procedural stonework for the shoulder-view wall renderer."""
from functools import lru_cache
from pathlib import Path
import hashlib
import re

ROOT = Path(__file__).resolve().parent
WIDTH, HEIGHT = 32, 80


def entries(path, name):
    body = re.search(rf"\b{name}\[.*?=\s*\{{(.*?)\}};", path.read_text(), re.S)[1]
    return [int(value) for value in re.findall(r"\d+", body)]


def noise(x, y):
    n = (x * 374761393 + y * 668265263) & 0xffffffff
    n = ((n ^ (n >> 13)) * 1274126177) & 0xffffffff
    return n ^ (n >> 16)


def mortar_and_stone(x, y, corners):
    """Horizontal courses run through the full bay and both corner variants."""
    course, row = divmod(y - 9, 7)
    joint = (x + (0 if course & 1 else 8)) & 15
    block = ((x + (0 if course & 1 else 8)) // 16) & 1
    grain = noise(x, y) % 11
    grain = -1 if grain < 2 else 1 if grain > 8 else 0

    # Large, muted courses at the crown and floor; the narrow lip gives
    # the wall a top and bottom without a repeated ornamental silhouette.
    if y < 9:
        return (13, 15, 13, 12, 12, 10, 9, 8, 9)[y] + grain
    if y >= 71:
        return (9, 12, 12, 11, 10, 10, 10, 9, 8)[y - 71] + grain

    # Corner stones key into alternating courses instead of forming a stripe.
    edge = 4 + 2 * (course & 1)
    quoin = ((corners & 1) and x < edge) or ((corners & 2) and x >= WIDTH - edge)
    quoin_joint = ((corners & 1) and x == edge) or ((corners & 2) and x == WIDTH - edge - 1)
    if row == 0:
        return 7 + (grain > 0)
    if quoin:
        return 11 + (row == 1) - (row == 6) + grain
    if quoin_joint or joint == 0:
        return 8 + (row == 1) + min(grain, 0)
    stone = 10 + ((noise(block, course) >> 3) & 1)
    return stone + (row == 1) - (row == 6) + grain


def supported_arch(x, y, kind):
    """Rebuild a corner pier or one arch return, on the new wall palette."""
    base = mortar_and_stone(x, y, 3 if kind in (0, 1, 4, 7) else 0)
    width = 5 + (kind in (1, 4, 7)) * 2
    pillar = abs(2*x-31) < width*2 if kind in (0, 1, 4, 7) else (
        x < width if kind in (2, 5) else x >= WIDTH-width)
    if y > 35 and pillar:
        if y in (36, 37, 68, 69, 70):
            return base+2
        return base+1
    if kind and 16 < y < 40:
        distance=abs(2*x-31) if kind in (1, 4, 7) else (
            2*x if kind in (2, 5) else 62-2*x)
        band = 25 + distance*distance//320
        if band <= y < band+2:
            return base-1
    return base


def main():
    palette = entries(ROOT / "assets.h", "palette")
    shades = entries(ROOT / "shades.h", "shades")
    rgb = [tuple((value >> shift) & 31 for shift in (0, 5, 10)) for value in palette]
    assert len(shades) == 16 * 256

    @lru_cache(maxsize=None)
    def grey(level):
        # Slightly cool slate with little saturation so neighboring door
        # arches remain the main contrast in the wall.
        tone = (level, level, level + 1)
        return min(range(168), key=lambda i: sum((a-b)**2 for a,b in zip(rgb[i], tone)))

    result = bytearray()
    for corners in range(20):
        wall = [grey(mortar_and_stone(x, y, corners)) if corners<4 else
                (67 if x%8==0 else 101 if (noise(x,y)&3)==0 else 73) if corners==4 else
                (13 if (noise(x,y)&3)==0 else 23) if corners==5 else
                grey(11 + (noise(x,y)%5==0) - (x%16==0 or y%40==0)*3) if corners==14 else grey(5+(x%8==2)*2) if corners==15 else grey(13+(noise(x,y)%7==0)) if corners==16 else grey(13+(y%10==1)-(y%10==0)*3-((x+(y//10%2)*8)%16==0)*2) if corners==17 else grey(14+(noise(x,y)%13==0)-(y>=77)*3-(x%16==0)) if corners==18 else grey(3 if y>24+((2*x-31)**2)//50 and 3<x<28 else 10) if corners==19 else grey(supported_arch(x,y,corners-6))
                for y in range(HEIGHT) for x in range(WIDTH)]
        for level in range(16):
            result.extend(shades[level * 256 + index] for index in wall)
    assert len(result) == 20 * 16 * WIDTH * HEIGHT and 255 not in result
    bank = ROOT / "masonry-textures.bin"
    bank.write_bytes(result)
    digest = hashlib.sha256(result).hexdigest()
    (ROOT / "masonry_bank.s").write_text(
        f'@ SHA256 {digest}\n.section .rodata\n.balign 4\n'
        '.global masonryTextures\nmasonryTextures:\n.incbin "masonry-textures.bin"\n'
    )
    print(f"Built twenty masonry and prop profiles, {len(result)} bytes, SHA256 {digest}")


if __name__ == "__main__":
    main()
