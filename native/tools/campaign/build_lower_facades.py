"""Approved 8-colour facade tiles, compact segments, existing 32x80 cache.

All coordinates emitted here are already reflected into the runtime world.
Source art and review geometry are retained under source_assets/town_lower.
"""
import json, math, struct, re, colorsys

import sys

def palette(root):
    p=root/'source_assets/town_lower'
    house=list(struct.unpack('<8H',(p/'palette-8.bgr555').read_bytes()))
    cathedral=list(struct.unpack('<8H',(p/'cathedral/palette.bgr555').read_bytes()))
    cathedral=[sum((((v>>s)&31)*(85 if i==7 else 75)//100)<<s for s in (0,5,10)) for i,v in enumerate(cathedral)]
    return house+list(struct.unpack('<8H',(p/'specific/palette.bgr555').read_bytes()))+cathedral

def build(root,add,fast,townpal=None):
    p=root/'source_assets/town_lower'; materials=[]; faces=[]; owners=[]; far_faces=[]; far_owners=[]; owner=0
    if townpal is None:townpal=list(map(int,re.search(r'townPalette\[168\]=\{([^}]+)',(root/'campaign/town_assets.h').read_text())[1].split(',')))
    rgb=[tuple(((v>>k)&31)/31 for k in (0,5,10)) for v in townpal]
    tone=[]
    for c in rgb:
        h,s,v=colorsys.rgb_to_hsv(*c);target=colorsys.hsv_to_rgb(h,s*.9,v*.85)
        candidates=[]
        for j in range(1,167):
            hh,ss,vv=colorsys.rgb_to_hsv(*rgb[j]);dh=min(abs(hh-h),1-abs(hh-h))
            if vv<=v+1e-9 and ss<=s+1e-9 and (ss<.08 or s<.08 or dh<=1/12):candidates.append(j)
        tone.append(min(candidates,key=lambda j:sum((rgb[j][k]-target[k])**2 for k in range(3))))
    for folder,names,base in [(p,['stone','wood','plaster','door','window','forge'],143),(p/'cathedral',['stone','window','portal'],159),(p/'specific',['smith-stone','smith-window','cottage-stone','cottage-window','cottage-door','adria-wood','adria-window','adria-door'],151),(p/'smithy',['workshop'],0)]:
        for name in names:
            approved_stone=folder==p/'cathedral' and name=='stone'
            masonry=root/'source_assets/cathedral_brick_review'
            source=masonry/'stone-candidate.3bpp' if approved_stone else folder/f'{name}.3bpp'
            if name=='smith-stone':source=p/'smithy/wall.3bpp'
            raw=source.read_bytes();height=len(raw)*8//(32*3)
            material_base=143 if name.startswith(('smith-','adria-')) else base
            color_map=json.loads((masonry/'mapping.json').read_text())['palette_indices'] if approved_stone else list(range(material_base,material_base+8))
            if name=='workshop':
                targets=json.loads((p/'smithy/mapping.json').read_text())['workshop_rgb']
                color_map=[min(range(1,168),key=lambda i:sum((((townpal[i]>>s)&31)*255//31-c)**2 for s,c in zip((0,5,10),rgb))) for rgb in targets]
            assert height in (32,64)
            # Expand at build time to the fixed raster format, then LZ77 compress.
            # This removes per-pixel division/bit extraction during cache misses.
            values=[]
            for i in range(32*height):
                bit=i*3;at=bit//8;v=raw[at] | ((raw[at+1]<<8) if at+1<len(raw) else 0)
                values.append(color_map[(v>>(bit%8))&7])
            if folder==p/'cathedral' and name=='portal':
                # Keep the arch stones and red threshold; darken only the
                # recessed opening, using existing shared shadow palette entries.
                for y in range(26,58):
                    half=13*math.sqrt(max(0,1-((36-y)/10)**2)) if y<36 else 13
                    for x in range(32):
                        if abs(x-15.5)<half:
                            old=values[y*32+x]-base
                            values[y*32+x]=152 if old>=3 else 151
            expanded=bytes(values[(y%32 if height==32 else y*64//80)*32+x] for y in range(80) for x in range(32))
            expanded=bytes(tone[v] for v in expanded)
            if approved_stone:
                cathedral_stone=expanded
            elif folder==p/'cathedral' and name=='window':
                # Preserve the original cross and its bevel in 32x64 source coordinates.
                expanded=bytes(expanded[y*32+x] if (15<=x<=16 and 25<=sy<=45) or
                               (9<=x<=22 and 30<=sy<=32) else cathedral_stone[y*32+x]
                               for y in range(80) for sy in [y*64//80] for x in range(32))
            packed=fast(expanded);materials.append((add(packed),len(packed),height,base))
            if folder == p/'cathedral' and name == 'window' and '--reserve-window' in sys.argv:
                # The replacement window occupied a fixed-size slot.
                assert len(packed) <= 524
                add(bytes(524-len(packed)))
    def face(mat,ax,az,bx,bz,h,u,nx,nz):
        # native cropped X/Z -> world X/Z, plus an outward unit normal.
        owners.append(owner)
        faces.append((mat,round(ax),round(80*256-az),round(bx),round(80*256-bz),round(h),max(1,round(u)),round(nx*256),round(-nz*256)))
    far_replaced=set()
    for b in json.loads((p/'source-layout.json').read_text()):
        owner=b['id']
        for _,side,ax,az,bx,bz,kind in b['segments']:
            if b['id']==4 and ((side==3 and az>=56*256 and ax<57*256) or (side==0 and ax==52*256 and az>=53*256) or (side==1 and ax==57*256 and az>=53*256)):continue
            length=math.hypot(bx-ax,bz-az)/256
            mat=1 if b['id'] in (1,9) else 2
            if b['id']==4:mat=0
            if kind==2:mat=5 if b['id']==4 else 3
            if kind!=2 and side in (1,3) and length>=3 and b['id'] not in (4,9):mat=4
            repeat=max(1,round(length/2)) if mat==4 else length/2 if mat<3 else 1
            nx,nz=[(-1,0),(1,0),(0,-1),(0,1)][side]
            if b['id'] in (1,4,9):
                base=11 if b['id']==1 else 14 if b['id']==9 else 9
                if b['id'] in (1,9) and kind==2:mat=13 if b['id']==1 else 16;repeat=1
                else:mat=base
                feature=(b['id']==1 and side==3 and length>=3) or (b['id'] in (4,9) and side==1 and length>=2 and kind!=2)
                if feature:
                    vx=(bx-ax)/length;vz=(bz-az)/length;cx=(ax+bx)/2;cz=(az+bz)/2;aa=(cx-vx/2,cz-vz/2);bb=(cx+vx/2,cz+vz/2)
                    first=len(faces)
                    face(base,ax,az,*aa,b['height']*256,max(.5,(length-1)/4)*32,nx,nz)
                    face(12 if b['id']==1 else 15 if b['id']==9 else 10,*aa,*bb,b['height']*256,32,nx,nz)
                    face(base,*bb,bx,bz,b['height']*256,max(.5,(length-1)/4)*32,nx,nz)
                    # Far facade uses one continuous masonry/wood wall in place
                    # of the three window-panel segments. Doors are never merged.
                    face(base,ax,az,bx,bz,b['height']*256,length*16,nx,nz)
                    far_faces.append(faces.pop());far_owners.append(owners.pop())
                    for k in range(first,first+3):far_replaced.add(k)
                    continue
            if b['id']==4:repeat=max(1,length/2)
            face(mat,ax,az,bx,bz,b['height']*256,repeat*32,nx,nz)
        if b['id']==4:
            face(17,52*256,53*256,57*256,53*256,b['height']*256,32,0,1)
            # All four faces of each post extend upward at render time.
            # Leave the space above Griswold open between the two posts.
            for x,z in [(52*256,56*256),(57*256,56*256)]:
                r=24
                for ax,az,bx,bz,nx,nz in [(x-r,z-r,x-r,z+r,-1,0),(x+r,z-r,x+r,z+r,1,0),(x-r,z-r,x+r,z-r,0,-1),(x-r,z+r,x+r,z+r,0,1)]:face(1,ax,az,bx,bz,b['height']*256,8,nx,nz)
    owner=10
    layout=json.loads((p/'cathedral/layout.json').read_text());points=layout['points']
    # Portal panel centred over native stair cell (25,29), facing south.
    # Roof/tower omitted; original cathedral walk mask and stair trigger remain.
    scale=9
    def world(a):return ((25.5+a[1]*scale-8)*256,(29.5-(a[0]+.72973)*scale-8)*256)
    for edge in layout['edge_materials']:
        i=edge['edge'];a=points[i];b=points[(i+1)%len(points)]
        ax,az=world(a);bx,bz=world(b);length=math.hypot(bx-ax,bz-az)
        # Source polygon is CCW; this transform also preserves its orientation.
        nx,nz=(bz-az)/length,-(bx-ax)/length
        mat=6+['stone','window','portal'].index(edge['material'])
        repeat=edge['length']/.22 if mat==6 else 1
        # The recessed entrance is bounded by two reveals and its rear panel.
        if i in (12,13,14):mat|=256
        face(mat,ax,az,bx,bz,(layout['top']-layout['bottom'])*scale*256,repeat*32,nx,nz)
    # Material batches bound texture churn; scene depth resolves overlap.
    for i,f in enumerate(faces):
        if i not in far_replaced:far_faces.append(f);far_owners.append(owners[i])
    ordered=sorted(zip(faces,owners),key=lambda pair:pair[0][0])
    faces=[f for f,o in ordered];owners=[o for f,o in ordered]
    bounds=[]
    for o in range(11):
        group=[f for f,owner_id in ordered if owner_id==o]
        bounds.append((min(min(f[1],f[3]) for f in group),min(min(f[2],f[4]) for f in group),max(max(f[1],f[3]) for f in group),max(max(f[2],f[4]) for f in group),max(f[5] for f in group)) if group else (0,0,0,0,0))
    header='\n/* Approved roofless facade assets, runtime world coordinates. */\n'
    header+='static const unsigned lowerMaterials[][4]={'+','.join('{'+','.join(map(str,f))+'}' for f in materials)+'};\n'
    header+='static const short lowerFaces[][9]={'+','.join('{'+','.join(map(str,f))+'}' for f in faces)+'};\n'
    header+='static const u8 lowerFaceOwners[]={'+','.join(map(str,owners))+'};\n'
    header+='static const short lowerBuildingBounds[][5]={'+','.join('{'+','.join(map(str,b))+'}' for b in bounds)+'};\n'
    header+='static const short lowerFarFaces[][9]={'+','.join('{'+','.join(map(str,f))+'}' for f in far_faces)+'};\n'
    header+='static const u8 lowerFarOwners[]={'+','.join(map(str,far_owners))+'};\n'
    report=dict(wall_quads=len(faces),triangles=2*len(faces),texture_bytes=sum(f[1] for f in materials),palette_bytes=48,geometry_bytes=(len(faces)+len(far_faces))*18+len(faces)+len(far_faces)+110,cache_bytes=8*2560,extra_cache_bytes=0,extra_metadata_bytes=68,cache_storage="runtimePieces + connectQueue lower 7680 bytes; invalidated on area load",codec='LZ77 of build-expanded 8-colour palette indices',cathedral_native_portal=[25.5,29.5],cathedral_collision='original SOL retained')
    (root/'campaign/lower-facades.json').write_text(json.dumps(report,indent=2)+'\n')
    return header
