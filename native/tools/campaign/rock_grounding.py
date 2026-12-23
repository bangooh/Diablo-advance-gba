"""Reviewed source-rock silhouettes and stable world-space contact anchors.

The polygons only remove surrounding native dirt/water pixels. They do not
paint, stretch or replace rock pixels. Coordinates refer to the existing
unmodified native composite, before palette conversion. The round footprint
matches the horizontal width of the camera-facing art at every camera yaw.
"""
from PIL import Image, ImageDraw

ROCK_OUTLINES = {
 (224,26,225,226,227,228,229,230): ((192,103), [(47,0),(59,0),(61,4),(72,2),(83,9),(94,20),(104,17),(113,15),(124,18),(136,29),(146,43),(146,55),(136,62),(120,68),(110,75),(94,79),(82,73),(75,71),(60,66),(47,60),(33,50),(32,44),(18,40),(12,35),(15,25),(21,17),(31,9)]),
 (231,232,233,234): ((128,128), [(80,41),(83,42),(88,50),(97,54),(107,65),(115,76),(111,83),(109,97),(101,105),(88,110),(77,108),(69,114),(58,115),(46,110),(37,108),(34,106),(23,104),(20,97),(22,89),(28,85),(29,72),(33,68),(46,67),(51,60),(62,55),(71,49),(77,47)]),
 (220,221,19,20): ((128,63), [(97,10),(104,10),(110,15),(113,21),(117,30),(116,36),(108,40),(94,40),(86,37),(82,32),(84,25),(90,18),(91,13)]),
 (223,26,27,28): ((128,69), [(63,0),(70,0),(74,4),(77,9),(84,19),(82,28),(75,33),(65,34),(54,31),(48,26),(49,20),(54,12),(57,5)]),
 (218,26,219,28): ((128,63), [(42,9),(46,11),(49,18),(51,24),(56,31),(53,37),(44,40),(29,39),(20,38),(14,32),(15,25),(22,19),(29,17),(30,14),(35,11)]),
 (222,22,23,24): ((128,69), [(70,0),(74,0),(78,8),(82,19),(80,25),(72,29),(64,28),(52,29),(46,25),(46,20),(49,13),(56,9),(64,9),(65,4)]),
 (1166,279,1167,1168): ((128,63), [(25,8),(32,9),(36,16),(39,20),(45,22),(53,27),(56,31),(53,36),(44,39),(33,38),(26,36),(18,35),(14,30),(15,24),(20,16)]),
 (227,228,229,230): ((128,101), [(0,5),(10,0),(16,5),(24,13),(31,20),(38,17),(48,15),(60,20),(68,29),(77,42),(81,53),(77,60),(67,66),(54,68),(48,73),(35,73),(23,68),(13,63),(9,55),(5,39),(0,35)]),
 (224,26,225,226): ((128,71), [(47,0),(55,0),(62,6),(66,15),(65,29),(60,35),(64,41),(68,51),(64,59),(52,63),(40,56),(32,49),(31,44),(20,41),(14,37),(12,31),(16,23),(25,13),(34,6)]),
}

def rock_image(image, source_pieces, transparent=0):
    size,outline=ROCK_OUTLINES[tuple(source_pieces)]
    assert image.size==size,(tuple(source_pieces),image.size,size)
    mask=Image.new('1',size);ImageDraw.Draw(mask).polygon(outline,fill=1)
    # Preserve the input palette and every retained source pixel exactly.
    out=Image.new('P',size,transparent);out.putpalette(image.getpalette() or [0]*768)
    out.paste(image,(0,0),mask)
    occupied=out.point(lambda c:255 if c!=transparent else 0,'1')
    box=occupied.getbbox();assert box
    out=out.crop(box)
    width=out.width
    # Isometric feet cover a shallow ellipse. Anchor its centre, not the
    # front-most pixel; use the same convention for every source rock.
    return out,width//2,out.height-1-max(1,width//8),width*2

def rock_contact(positions, grid, sol):
    cells=[]
    for x,z in positions:
        n=grid[z+8][x+8]
        if n and n!=279 and sol[n-1]&1:cells.append((x,79-z))
    assert cells,'rock has no non-water solid source cell'
    x=(sum(a*256+128 for a,b in cells)+len(cells)//2)//len(cells)
    z=(sum(b*256+128 for a,b in cells)+len(cells)//2)//len(cells)
    return x,z,sorted(b*80+a for a,b in cells)
