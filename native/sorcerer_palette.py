"""Correct cool fringe colors bordering the Sorcerer's red cloth."""
# The source palette's dark blue-gray ramp is shared by cloth edges and
# casting light. Only samples adjacent to a red cloth pixel use the repair.
CLOTH_FRINGE = frozenset(range(184, 191)) | {134, 135}
CAST_CLOTH_FRINGE = frozenset(range(188, 191))
CLOTH_NEIGHBORS = (
    (-1, -1), (0, -1), (1, -1),
    (-1, 0), (1, 0),
    (-1, 1), (0, 1), (1, 1),
)


def cloth_edge_lut(source_palette, colors):
    source = [tuple(source_palette[i:i + 3]) for i in range(0, 768, 3)]
    cloth = {i for i, (red, green, blue) in enumerate(source)
             if red >= 40 and red > max(green, blue) + 20}
    warm = {i: rgb for i, rgb in enumerate(colors)
            if rgb[0] >= rgb[1] >= rgb[2]}
    corrected = {}
    for i in sorted(CLOTH_FRINGE):
        red, green, blue = source[i]
        luma = (54 * red + 183 * green + 19 * blue) // 256
        target = (luma * 5 // 4, luma * 7 // 8, luma * 3 // 4)
        corrected[i] = min(warm, key=lambda j: sum((a-b)**2 for a, b in zip(warm[j], target)))
    return cloth, corrected


def render_palette_rows(rows, base, cloth, corrected, casting=False):
    """Map CL2 samples without changing opacity or modifying the source rows."""
    fringe = CAST_CLOTH_FRINGE if casting else CLOTH_FRINGE
    height = len(rows)
    width = len(rows[0])
    mapped = [[base[pixel] if pixel >= 0 else -1 for pixel in row] for row in rows]
    for y, row in enumerate(rows):
        for x, pixel in enumerate(row):
            if pixel not in fringe:
                continue
            if any(0 <= x+dx < width and 0 <= y+dy < height and
                   rows[y+dy][x+dx] in cloth for dx, dy in CLOTH_NEIGHBORS):
                mapped[y][x] = corrected[pixel]
    return mapped
