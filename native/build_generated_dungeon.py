"""Pack the existing wall, collision and floor data used by runtime Cathedral generation."""
from pathlib import Path
import re
import struct

ROOT = Path(__file__).resolve().parent


def numbers(text, pattern):
    return list(map(int, re.findall(r"\d+", re.search(pattern, text, re.S)[1])))


def write(path, lines):
    (ROOT / path).write_text("\n".join(lines) + "\n")


def make_dungeon_tables():
    source = (ROOT / "dungeon_map.h").read_text()
    cells, pieces, floor = (
        numbers(source, name + r"\[.*?\]\s*=\s*\{([^}]+)")
        for name in ("dungeonCells", "dungeonPieces", "dungeonFloor")
    )
    assert len(cells) == len(pieces) == len(floor) == 6400
    solid = (ROOT / "L1.SOL").read_bytes()
    assert len(solid) == 453
    tiles = list(struct.iter_unpack("<4H", (ROOT / "L1.TIL").read_bytes()))
    ids = set(range(1, 27)) | set(range(57, 69)) | {128, 129, 130}
    material = [0] * 454
    for kind, piece, variant in zip(cells, pieces, floor):
        if kind:
            material[piece] = variant
    lines = [
        "/* Native macro and collision data from the project’s supplied L1 files. */",
        "static const u16 generatedMacroPieces[131][4]={",
    ]
    for macro in sorted(ids):
        lines.append(f"[{macro}]={{" + ",".join(str(piece + 1) for piece in tiles[macro - 1]) + "},")
    lines.append("};")
    for name, values in (
        ("generatedPieceSolid", [1] + [value & 1 for value in solid]),
        ("generatedPieceFloor", material),
    ):
        lines.append(f"static const u8 {name}[454]={{" + ",".join(map(str, values)) + "};")
    write("generated_dungeon_tiles.h", lines)


def make_lit_floor():
    shades = numbers((ROOT / "shades.h").read_text(), r"shades\[.*?=\s*\{(.*)\};")
    floor = numbers((ROOT / "floor_assets.h").read_text(), r"original_floor\[.*?=\s*\{(.*)\};")
    assert len(shades) == 16 * 256 and len(floor) == 4 * 1024
    lines = ["#if HW_FLOOR","static const u8 litFloor[1][16][1024]={","#else",
             "static const u8 litFloor[4][16][1024]={","#endif"]
    for variant in range(4):
        if variant == 1:
            lines.append("#if !HW_FLOOR")
        lines.append("{")
        pixels = floor[variant * 1024:(variant + 1) * 1024]
        for shade in range(16):
            values = [shades[shade * 256 + index] if shade != 15 else 0 for index in pixels]
            lines.append("{" + ",".join(map(str, values)) + "},")
        lines.append("},")
    lines.extend(["#endif","};"])
    write("floor_lit_assets.h", lines)


if __name__ == "__main__":
    make_dungeon_tables()
    make_lit_floor()
