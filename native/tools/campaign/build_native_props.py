"""Original CEL/MIN composites with deduplicated ROM rows and stable strip anchors."""
from PIL import Image, ImageDraw
import struct

TREE_PIECES = {105,117,128,129,130,156,157,158,160,162,168,169,170,
               180,181,182,212,213,214,216,217,358,359,360,362,363,364}
CHURCHYARD_PIECES = set(range(1050,1119))
GRAVE_PIECES = set(range(970,1050))
# Source SOL-solid tree bases; branch-only cells need no unique floor tile.
TREE_ROOT_PIECES = {157,168,180,213,359,362,363,364}

ROCK_PIECES = {218,219,221,222,223,224,225,226,227,229,231,232,233,234,1167}
# Native tree families include the ground-only pieces between their branches.
TREE_FAMILIES = [{105,106,107,108},set(range(116,132)),set(range(132,164)),
                 set(range(164,172)),set(range(172,184)),set(range(184,218)),set(range(358,366))]

import sys

def groups(grid, building_ids):
    # Central original well: source MIN pieces 258..261, one native view.
    yield [(x-8,z-8) for z in (70,71) for x in (60,61)],2
    macros={};rocks={}
    for z in range(0,80,2):
        for x in range(0,80,2):
            positions=[(x+(k&1),z+(k>>1)) for k in range(4)]
            if any(building_ids[zz*80+xx] for xx,zz in positions):continue
            pieces={grid[zz+8][xx+8] for xx,zz in positions}
            if pieces&CHURCHYARD_PIECES:
                yield positions,3
                continue
            if pieces&GRAVE_PIECES:
                yield positions,4
                continue
            if pieces&ROCK_PIECES:
                rocks[x,z]=positions
                continue
            for family,ids in enumerate(TREE_FAMILIES):
                if pieces&ids:
                    macros[x,z]=(family,positions,bool(pieces&TREE_PIECES));break
    # Source large boulder: left TIL (224,26,225,226), right TIL
    # (227,228,229,230). Keep their original four-by-two footprint and one
    # projection/depth anchor. Do not merge unrelated adjacent cliff pieces.
    for x,z in list(rocks):
        if (x,z) not in rocks:continue
        positions=rocks.pop((x,z))
        left=tuple(grid[zz+8][xx+8] for xx,zz in positions)
        right=rocks.get((x+2,z))
        if left==(224,26,225,226) and right and tuple(grid[zz+8][xx+8] for xx,zz in right)==(227,228,229,230):
            positions+=rocks.pop((x+2,z))
        yield positions,1
    while macros:
        seed=next(iter(macros));family=macros[seed][0];pending=[seed];positions=[];visible=False
        while pending:
            p=pending.pop()
            if p not in macros or macros[p][0]!=family:continue
            _,part,has_tree=macros.pop(p);positions+=part;visible|=has_tree
            x,z=p
            pending += [(x+dx,z+dz) for dx in (-2,0,2) for dz in (-2,0,2) if dx or dz]
        if visible:yield positions,0

def upright_images(images):
    """Separate native base diamonds from the standing art, without repainting.

    The exact base texels are sampled by the terrain builder. Keeping them in
    a camera-facing sprite turns flat ground into a large opaque wall.
    """
    result={}
    for n,original in images.items():
        im=original.copy()
        for y in range(224,256):
            half=2*min(y-224,255-y)+1
            for x in range(32-half,32+half):im.putpixel((x,y),0)
        result[n]=im
    return result

def composite(images,grid,positions):
    x0=min(x for x,z in positions);z0=min(z for x,z in positions)
    nx=max(x for x,z in positions)-x0+1;nz=max(z for x,z in positions)-z0+1
    canvas=Image.new('P',((nx+nz)*32,256+(nx+nz-2)*16),0)
    for x,z in sorted(positions,key=lambda p:(sum(p),p[1],p[0])):
        image=images[grid[z+8][x+8]];dx,dz=x-x0,z-z0
        canvas.paste(image,((nz-1+dx-dz)*32,(dx+dz)*16),image.point(lambda c:255 if c else 0,'1'))
    box=canvas.getbbox()
    if not box:return None
    ax=(nx+nz)*16-box[0];ay=224+(nx+nz)*8-box[1]
    return canvas.crop(box),ax,ay,(2*x0+nx)*128,(160-2*z0-nz)*128

def well_without_ground(image):
    """Mask only the surrounding dirt of native 258..261, preserving masonry.

    The well body overlaps the base microtiles, so the tree diamond mask
    cannot be used here. Outline coordinates refer to the native composite.
    """
    assert image.size == (128,86), image.size
    outline=[(32,0),(95,0),(95,38),(99,45),(99,53),(95,59),
             (87,64),(75,68),(64,70),(52,68),(40,64),(32,59),
             (28,53),(28,45),(32,38)]
    mask=Image.new('1',image.size);ImageDraw.Draw(mask).polygon(outline,fill=1)
    out=Image.new('P',image.size,0);out.paste(image,(0,0),mask)
    return out

def lower_well_view(image,ax,ay):
    # The source has one view. Flatten the visible basin (upper two thirds)
    # while preserving the front masonry height; this is a 2D lower-view
    # adaptation, not newly recovered hidden geometry or a second source view.
    split=image.height*2//3
    basin=max(1,split*2//3)
    out=Image.new('P',(image.width,basin+image.height-split),0)
    out.paste(image.crop((0,0,image.width,split)).resize((image.width,basin),Image.Resampling.NEAREST),(0,0))
    out.paste(image.crop((0,split,image.width,image.height)),(0,basin))
    return out,ax,ay-(split-basin)

def build(images,grid,building_ids,sol,lut,add,compress):
    frames=[];instances=[];seen={};cells=[0]*6400;counts=[0,0,0,0,0];row_cache={};row_bytes=0;table_bytes=0
    upright=upright_images(images)
    # The historical build appended grounded rocks after the complete town bank.
    deferred_rocks = '--defer-rocks' in sys.argv
    rock_collisions=[];rock_released=set()
    from rock_grounding import rock_image,rock_contact
    from town_access import select
    selected,released,path,access=select(list(groups(grid,building_ids)),grid,building_ids,sol)
    for positions,kind in selected:
        counts[kind]+=1
        if kind==3:
            for x,z in positions:
                n=grid[z+8][x+8];cells[(79-z)*80+x]=int(bool(n and sol[n-1]&1))
            continue
        composed=composite(upright if kind in (0,3,4) else images,grid,positions)
        if composed is None:continue
        image,ax,ay,wx,wz=composed
        if kind==1 and not deferred_rocks:
            key=tuple(grid[z+8][x+8] for x,z in positions)
            image,ax,ay,radius=rock_image(image,key)
            wx,wz,released_cells=rock_contact(positions,grid,sol)
            rock_collisions.append((wx,wz,radius));rock_released.update(released_cells)
        if kind==2:
            image,ax,ay=lower_well_view(well_without_ground(image),ax,ay)
            box=image.getbbox();image=image.crop(box);ax-=box[0];ay-=box[1]
        raw=bytes(255 if c==0 else lut[c] for c in image.tobytes())
        key=(image.size,ax,ay,raw)
        if key not in seen:
            ids=[];rows=max(1,38400//image.width)
            assert image.width<=38400
            for y in range(0,image.height,rows):
                height=min(rows,image.height-y);part=raw[y*image.width:(y+height)*image.width]
                # Deduplicated ROM rows: no runtime decompression or scratch.
                table=bytearray()
                for row in range(height):
                    line=part[row*image.width:(row+1)*image.width]
                    solid=[x for x,c in enumerate(line) if c!=255]
                    first=min(solid) if solid else 0;end=max(solid)+1 if solid else 0
                    span=line[first:end]
                    if span not in row_cache:
                        row_cache[span]=add(span);row_bytes+=len(span)
                    table.extend(struct.pack('<IHH',row_cache[span],first,end))
                ids.append(len(frames));table_bytes+=len(table)
                frames.append((add(table),len(table),image.width,height,ax,ay,y,image.height))
            seen[key]=ids
        instances += [(wx,wz,frame,kind) for frame in seen[key]]
        for x,z in positions:
            n=grid[z+8][x+8];cells[(79-z)*80+x]=int(bool(n and sol[n-1]&1))
    def rows(name,typ,values,width):
        return 'static const '+typ+' '+name+'[]['+str(width)+']={'+','.join('{'+','.join(map(str,row))+'}' for row in values)+'};'
    header=['#define TOWN_NATIVE_PROP_ROWS 1',rows('townNativePropFrames','unsigned',frames,8),rows('townNativeProps','short',instances,4),
            'static const u8 townNativePropCells[6400]={'+','.join(map(str,cells))+'};']
    if not deferred_rocks:header += ['#define TOWN_ROCK_GROUNDED 1',rows('townRockCollision','short',rock_collisions,3),'static const u16 townRockReleasedCells[]={'+','.join(map(str,sorted(rock_released)))+'};']
    header += ['static const u16 townRemovedRockCells[]={'+','.join(map(str,released))+'};']
    from build_low_fences import build as build_fences
    mesh,mesh_report=build_fences(images,grid,selected,sol,lut,add,compress)
    header+=mesh
    return header,dict(**access,churchyard_mesh=mesh_report,churchyard_faces=mesh_report["faces"],churchyard_geometry="world-fixed thin source-stone mesh",wirt_route=path,sprites=len(seen),decode_strips=len(frames),draw_instances=len(instances),trees=counts[0],rocks=counts[1],wells=counts[2],churchyard=counts[3],
                       graves=counts[4],compressed_bytes=0,row_bytes=row_bytes,row_table_bytes=table_bytes,unique_rows=len(row_cache),source='original CEL/MIN/TIL connected tree families and rock tiles',rock_collision=dict(shapes=len(rock_collisions),released_cells=len(rock_released),mode='world-centred circles from visible body width'),view='grounded rocks with surrounding floor removed; single original view; tree ground diamonds separated onto terrain; native graves; world-fixed low stone walls; well dirt removed; basin vertically flattened; runtime scale 1.5x')
