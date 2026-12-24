"""Remove isolated blue-gray fringe colors from solid world sprites."""
from collections import Counter
from pathlib import Path
import hashlib
import json
import re

ROOT = Path(__file__).resolve().parent
TRANSPARENT = 255
# The same packed blue-gray ramp found on the Sorcerer's red robe.
FRINGE = {1: 145, 104: 105, 115: 116, 59: 57, 77: 67, 82: 73, 109: 98, 114: 106, 142: 135, 165: 155, 166: 155}
SURROUND = ((-1, -1), (0, -1), (1, -1), (-1, 0),
            (1, 0), (-1, 1), (0, 1), (1, 1))


def opaque_material(palette):
    # A blue surround may be fabric or armor. Require an adjacent area of
    # warm or genuinely neutral material before correcting any isolated blue.
    return {i for i, (r, g, b) in enumerate(palette)
            if r >= 4 and r >= b and g >= b}


def frame_filter(frame, width, height, material, blue_material, fixed_foot=None):
    clean = bytearray(frame)
    count = 0
    for n, color in enumerate(frame):
        if color not in FRINGE:
            continue
        y, x = divmod(n, width)
        if fixed_foot:
            x0, y0, x1, y1 = fixed_foot
            if x0 <= x < x1 and y0 <= y < y1:
                continue
        nearby = []
        edge = False
        for dx, dy in SURROUND:
            xx, yy = x + dx, y + dy
            v = frame[yy * width + xx] if 0 <= xx < width and 0 <= yy < height else TRANSPARENT
            nearby.append(v)
            if (not dx or not dy) and v == TRANSPARENT:
                edge = True
        # Persistent blue lines and larger blue regions are authored colors.
        # Keep the mask and luminance of each corrected opaque edge sample.
        warm = sum(v in material for v in nearby)
        blue = sum(v in blue_material for v in nearby)
        saturated_edge = color in (165, 166) and edge and warm >= 1 and blue <= 4
        thin_edge = edge and warm >= 1 and blue <= 5
        if saturated_edge or thin_edge or (warm >= 6 and blue == 0):
            clean[n] = FRINGE[color]
            count += 1
    return clean, count


def entries(text, declaration):
    body = text.split(declaration, 1)[1].split("};", 1)[0]
    return [tuple(map(int, entry.split(","))) for entry in re.findall(r"\{([^}]+)\}", body)]


def update_bank(path, frames, material, blue_material, shoes, label):
    bank = bytearray(path.read_bytes())
    counts = Counter()
    for index, offset, width, height in frames:
        end = offset + width * height
        pixels, count = frame_filter(bank[offset:end], width, height, material, blue_material, shoes.get(index))
        if count:
            bank[offset:end] = pixels
            counts[label(index)] += count
    path.write_bytes(bank)
    return counts, hashlib.sha256(bank).hexdigest()


def main(magic_only=False, actors_only=False, ground_only=False):
    header = ROOT / "assets.h"
    text = header.read_text()
    values = map(int, re.search(r"palette\[.*?\]\s*=\s*\{([^}]+)", text)[1].split(","))
    palette = [tuple((v >> shift) & 31 for shift in (0, 5, 10)) for v in values]
    # Corrected pixels must not count as material for subsequent passes.
    material = opaque_material(palette) - set(FRINGE.values())
    blue_material = {i for i, (r,g,b) in enumerate(palette) if b > max(r,g)} | set(FRINGE.values())
    if ground_only:
        return clean_ground(material, blue_material)
    if not magic_only:
        shoe_spec = json.loads((ROOT / "idle-feet-patches.json").read_text())["patches"]
        warrior_feet = {item["name"]: item["box"] for item in shoe_spec if item["bank"] == "warrior"}
        ranged_feet = {item["index"]: item["box"] for item in shoe_spec if item["bank"] == "ranged"}
        warriors = 0
    
        def warrior(match):
            nonlocal warriors
            name, encoded = match.groups()
            pixels, count = frame_filter(bytes(map(int, encoded.split(","))), 122, 99, material, blue_material, warrior_feet.get(name))
            warriors += count
            return f"static const u8 {name}[]={{" + ",".join(map(str, pixels)) + "};" if count else match[0]
    
        text = re.sub(r"static const u8 ((?:player|walk|attack)_\d+_\d+)\[\]=\{([^}]+)\};", warrior, text)
        header.write_text(text)
    
        ranged = entries((ROOT / "ranged_assets.h").read_text(), "rangedFrames[]={")
        ranged_manifest = ROOT / "ranged-assets-manifest.json"
        ranged_meta = json.loads(ranged_manifest.read_text())
        staves = ranged_meta["staff_clip"][0]
        ranged_count, bank_sha = update_bank(ROOT / "ranged-pixels.bin",
            [(i, row[0], row[2], row[3]) for i, row in enumerate(ranged)
             if i < ranged_meta["hero_frames"] or i >= staves], material, blue_material, ranged_feet,
            lambda i: "rogue" if i < ranged_meta["clips"][1][0][0] else "sorcerer")
        ranged_meta["bank_sha256"] = bank_sha
        (ROOT / "ranged-assets-manifest.json").write_text(json.dumps(ranged_meta, indent=2) + "\n")
    
        monsters = entries((ROOT / "monster_assets.h").read_text(), "monsterFrames[]={")
        monster_count, _ = update_bank(ROOT / "monster-pixels.bin",
            [(i, row[0], row[1], row[2]) for i, row in enumerate(monsters)], material, blue_material, {}, lambda _: "monsters")
    
    if actors_only:
        return
    magic = (ROOT / "magic_assets.h").read_text()
    clips = entries(magic, "magicClips[]={")
    frames = entries(magic, "magicFrames[]={")
    rows = entries(magic, "magicRows[]={")
    magicpath = ROOT / "magic-pixels.bin"
    bank = bytearray(magicpath.read_bytes())
    cast = 0
    for art, (first, count, directions) in enumerate(clips):
        name = re.search(rf"^#define ART_(\w+) {art}$", magic, re.M)[1]
        # Fire/lightning/magic cast sheets also contain the light itself.
        # Leave those composited sheets and all spell overlays separate.
        if name not in ("WLSFM", "RLBFM", "SLTFM", "GOLEMA", "GOLEMW"):
            continue
        for start, width, height, *_ in frames[first:first+count*directions]:
            canvas = bytearray([TRANSPARENT]) * (width * height)
            spans = []
            for y, (offset, bounds) in enumerate(rows[start:start+height]):
                lo, hi = bounds & 255, bounds >> 8
                span = slice(y*width+lo, y*width+hi)
                canvas[span] = bank[offset:offset+hi-lo]
                spans.append((span, offset, hi-lo))
            corrected, n = frame_filter(canvas, width, height, material, blue_material)
            if n:
                for span, offset, size in spans:
                    bank[offset:offset+size] = corrected[span]
                cast += n
    magicpath.write_bytes(bank)
    magic_sha = hashlib.sha256(bank).hexdigest()
    manifest = ROOT / "magic-manifest.json"
    meta = json.loads(manifest.read_text())
    meta["sha256"] = magic_sha
    manifest.write_text(json.dumps(meta, indent=2) + "\n")
    asm = ROOT / "magic_bank.s"
    asm.write_text(re.sub(r"^@ SHA256 [0-9a-f]+", f"@ SHA256 {magic_sha}", asm.read_text()))
    if magic_only:return
    corrected_drops = clean_ground(material, blue_material)
    print(f"Blue-gray edge pixels corrected: warrior={warriors}, {dict(ranged_count)}, "
          f"{dict(monster_count)}, actor casts/golem={cast}, ground drops={corrected_drops}")


def clean_ground(material, blue_material):
    props = ROOT / "system_art.h"
    art = props.read_text()
    match = re.search(r"(static const u8 uiGroundPixels\[\d+\] = \{)([^}]+)", art)
    drops = bytearray(map(int, match[2].strip().strip(",").split(",")))
    corrected_drops = 0
    for offset, width, height, *_ in entries(art, "static const GroundArt uiGroundFrames[] = {"):
        end = offset + width * height
        drops[offset:end], n = frame_filter(drops[offset:end], width, height, material, blue_material)
        corrected_drops += n
    if corrected_drops:
        lines = [",".join(map(str, drops[i:i+32])) + "," for i in range(0, len(drops), 32)]
        props.write_text(art[:match.start(2)] + "\n" + "\n".join(lines) + "\n" + art[match.end(2):])
    return corrected_drops


if __name__ == "__main__":
    import sys
    main("--magic-only" in sys.argv, "--actors-only" in sys.argv, "--ground-only" in sys.argv)
