"""Convert CL2 missile frames and rebuild the native geometry tables."""
import math
import struct
from mpq_read import read_mpq

def frames(raw):
    count = struct.unpack_from('<I', raw)[0]
    if count != 14:
        raise ValueError('Unexpected firebolt animation')
    offsets = struct.unpack_from('<15I', raw, 4)
    for a,b in zip(offsets, offsets[1:]):
        frame = raw[a:b]
        pos = struct.unpack_from('<H', frame)[0]
        pixels = []
        while pos < len(frame):
            run = frame[pos]
            pos += 1
            if run < 128:
                pixels.extend([-1]*run)
            elif run >= 191:
                pixels.extend(frame[pos:pos+256-run])
                pos += 256-run
            else:
                pixels.extend([frame[pos]]*(191-run))
                pos += 1
        if len(pixels)%96:
            raise ValueError('Invalid CL2 row')
        rows = [pixels[i:i+96] for i in range(0,len(pixels),96)][::-1]
        pts = [(x,y) for y,row in enumerate(rows) for x,v in enumerate(row) if v>=0]
        xs,ys = zip(*pts)
        yield [row[min(xs):max(xs)+1] for row in rows[min(ys):max(ys)+1]]

def split(rows, lut, lum):
    w,h = len(rows[0]),len(rows)
    pts = [(x,y,lut[v]) for y,row in enumerate(rows) for x,v in enumerate(row) if v>=0]
    peak = max(lum[v] for x,y,v in pts)
    bright = [(x,y,max(1,lum[v]-peak*.65)**2) for x,y,v in pts if lum[v]>=peak*.72]
    weight = sum(v for x,y,v in bright)
    cx = sum((x+.5)*v for x,y,v in bright)/weight
    cy = sum((y+.5)*v for x,y,v in bright)/weight
    radius = max(math.hypot(x+.5-cx,y+.5-cy) for x,y,v in bright)+2
    far = sorted(pts,key=lambda p:(p[0]+.5-cx)**2+(p[1]+.5-cy)**2,reverse=True)[:max(4,len(pts)//4)]
    bx = sum(x+.5-cx for x,y,v in far)
    by = sum(y+.5-cy for x,y,v in far)
    length = math.hypot(bx,by)
    bx /= length
    by /= length
    data = bytearray([255])*(w*h*2)
    for x,y,v in pts:
        along = (x+.5-cx)*bx+(y+.5-cy)*by
        if along<=radius:
            data[y*w+x] = v
        if along>=0:
            data[w*h+y*w+x] = v
    return data

def fire(archive, palette):
    pal = read_mpq(archive,r'Levels\L1Data\L1_1.PAL')
    colors = [tuple(((v>>s)&31)*255//31 for s in (0,5,10)) for v in palette]
    lut = [min(range(len(colors)),key=lambda j:sum((colors[j][k]-pal[i*3+k])**2 for k in range(3))) for i in range(256)]
    lut[0] = 0
    # The later palette cleanup merged two dark entries. Fire kept the original slot.
    lut = [155 if v==154 else v for v in lut]
    lum = [(r*3+g*6+b)/10 for r,g,b in colors]
    return b''.join(split(rows,lut,lum) for d in range(1,17)
                    for rows in frames(read_mpq(archive,fr'Missiles\Fireba{d}.CL2')))
