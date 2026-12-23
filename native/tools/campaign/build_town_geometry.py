"""Source-footprint town geometry; visual reference is Drelvak's Tristram.
The reference's private conversion code is not used. Bounds below are measured
from the source town MIN/SOL composite, not newly arranged building positions.
"""
from PIL import Image
import json

def build(R,images,grid,files,lut,wall_palette,wall_lut,add,fast):
 # Native 96x96 tile coordinates, exclusive right/bottom. Roof orientation is
 # the visible source ridge, axis0 varies X; axis1 varies Z.
 specs=[('north cottage',26,48,31,53,0,390,320),('north house',46,40,55,47,1,430,350),
 ('tavern',46,54,57,65,0,440,400),('smithy',60,54,72,64,1,420,360),
 ('Gillian house',36,64,43,69,0,410,330),('Pepin house',46,74,56,81,1,430,350),
 ('east house',70,66,75,73,0,430,340),('south house',68,78,73,83,1,410,330),
 ('Adria hut',74,16,80,22,0,390,300)]
 buildings=[(x-8,z-8,xx-8,zz-8,axis,eave,rise) for _,x,z,xx,zz,axis,eave,rise in specs]
 building_ids=[0]*6400
 for i,(x,z,xx,zz,*_) in enumerate(buildings,1):
  for yy in range(z,zz):
   for xxx in range(x,xx):building_ids[yy*80+xxx]=i
 # Common wall/roof material swatches sampled from original art, unprojected
 # from source parallelograms. No screenshot pixels are used as game assets.
 source=Image.new('P',(3072,1664),0);source.putpalette(files['town.pal'])
 for x,y in sorted(((x,y) for y in range(96) for x in range(96)),key=sum):
  if grid[y][x] not in images:continue
  im=images[grid[y][x]].resize((32,128),Image.Resampling.NEAREST)
  source.paste(im,(1536+(x-y)*16-16,(x+y)*8),im.point(lambda v:255 if v else 0,'1'))
 # Coordinates measured in the source house crop at (992,800), shown at3x.
 def point(x,y):return 992+x/3,800+y/3
 quads=[(160,458,160,482,290,550,290,526), # stone under the eave
        (250,240,155,390,310,470,410,320), # shingle roof
        (486,476,486,556,529,531,529,451)] # shingle roof
 materials=[]
 for q in quads:
  coords=tuple(v for x,y in zip(q[::2],q[1::2]) for v in point(x,y))
  im=source.transform((32,80),Image.Transform.QUAD,coords,resample=Image.Resampling.NEAREST)
  raw=im.tobytes().translate(wall_lut);packed=fast(bytes(raw[i]|raw[i+1]<<4 for i in range(0,2560,2)))
  materials.append((add(packed),len(packed)))
 def walk(n):return n and (not files['town.sol'][n-1]&1)
 # Native rock pieces checked against TOWN.MIN/CEL, including low rocks that
 # the upper-scenery crop drops. One model per original 2x2 sector tile.
 rock_ids={218,219,221,222,223,224,225,226,227,229,231,232,233,234,1167}
 rocks=[]
 for rz in range(0,80,2):
  for rx in range(0,80,2):
   ids={grid[rz+8+dz][rx+8+dx] for dz in (0,1) for dx in (0,1)}&rock_ids
   if ids:
    large=bool(ids&{224,227,229,231,232})
    rocks.append(((rx+1)*256,(80-rz-1)*256,3 if large else 2))
 # Native props and cathedral geometry replace the unused legacy slices.
 # Keep empty compatibility arrays, but do not store their image streams.
 scenery=[];sprite_rows=[];ground=[grid[y+8][x+8] for y in range(80) for x in range(80)]
 # Under buildings/trees the bottom diamond can contain painted vertical art.
 # Borrow the nearest original open floor diamond, without changing SOL.
 for z in range(80):
  for x in range(80):
   n=grid[z+8][x+8];box=images[n].getbbox()
   if walk(n) or not box or box[1]>=208:continue
   options=[]
   for dz in range(-6,7):
    for dx in range(-6,7):
     xx,zz=x+dx,z+dz
     if not(0<=xx<80 and 0<=zz<80):continue
     nn=grid[zz+8][xx+8]
     if walk(nn) and not building_ids[zz*80+xx]:options.append((dx*dx+dz*dz,nn))
   if options:ground[z*80+x]=min(options)[1]
 # Largest solid rectangle per source building: keep original NPC alcoves open.
 boxes=[]
 for x0,z0,x1,z1,axis,eave,rise in buildings:
  options=[]
  for az in range(z0,z1):
   for ax in range(x0,x1):
    for bz in range(az+1,z1+1):
     for bx in range(ax+1,x1+1):
      if all(not walk(grid[z+8][x+8]) for z in range(az,bz) for x in range(ax,bx)):
       options.append(((bx-ax)*(bz-az),-abs(ax+bx-x0-x1)-abs(az+bz-z0-z1),ax,az,bx,bz))
  assert options
  _,_,ax,az,bx,bz=max(options);boxes.append((ax,az,bx,bz,(eave*115+50)//100))
 h=['/* Source-measured building bounds; textures are shared. */']
 h+=['static const u16 townBoxBuildings[][5]={'+','.join('{'+','.join(map(str,b))+'}' for b in boxes)+'};']
 h+=['static const unsigned townMaterials[][2]={'+','.join('{%d,%d}'%v for v in materials)+'};']
 h+=['static const u16 townBuildings[][7]={'+','.join('{'+','.join(map(str,v))+'}' for v in buildings)+'};']
 h+=['static const u8 townBuildingIds[6400]={'+','.join(map(str,building_ids))+'};']
 h+=['static const unsigned townSceneryFrames[][6]={'+','.join('{'+','.join(map(str,v))+'}' for v in sprite_rows)+'};']
 h+=['static const u16 townScenery[][3]={'+','.join('{%d,%d,%d}'%v for v in scenery)+'};']
 # Locate one existing exposed wall near each source-facing entrance. Keep
 # walkable cells and NPC coordinates intact; this is a facade texture only.
 targets=[(31,51),(55,45),(55,62),(62,63),(43,66),(55,79),(75,70),(73,81),(80,20)]
 doors=[]
 for i,(tx,tz) in enumerate(targets,1):
  choices=[]
  for z in range(80):
   for x in range(80):
    if building_ids[z*80+x]!=i or walk(grid[z+8][x+8]):continue
    for side,(dx,dz) in enumerate(((-1,0),(1,0),(0,-1),(0,1))):
     xx,zz=x+dx,z+dz
     if 0<=xx<80 and 0<=zz<80 and walk(grid[zz+8][xx+8]):choices.append(((xx+8-tx)**2+(zz+8-tz)**2,x,z,side))
  _,x,z,side=min(choices);doors.append((x,z,side))
 h+=['static const u8 townFacadeDoors[][3]={'+','.join('{%d,%d,%d}'%v for v in doors)+'};']
 # Merge coplanar source collision edges, keeping entrance art separate.
 groups={}
 for z in range(80):
  for x in range(80):
   bid=building_ids[z*80+x]
   if not bid or walk(grid[z+8][x+8]):continue
   for side,(dx,dz) in enumerate(((-1,0),(1,0),(0,-1),(0,1))):
    xx,zz=x+dx,z+dz
    if 0<=xx<80 and 0<=zz<80 and building_ids[zz*80+xx]==bid and not walk(grid[zz+8][xx+8]):continue
    mat=2 if doors[bid-1]==(x,z,side) else 0
    line=(x+(side==1)) if side<2 else (z+(side==3));start=z if side<2 else x
    groups.setdefault((bid,side,line,mat),[]).append(start)
 segments=[]
 for (bid,side,line,mat),starts in sorted(groups.items()):
  starts.sort();a=previous=starts[0]
  for n in starts[1:]+[999]:
   if n==previous+1:previous=n;continue
   if side<2:ax=bx=line*256;az=a*256;bz=(previous+1)*256
   else:az=bz=line*256;ax=a*256;bx=(previous+1)*256
   segments.append((bid,side,ax,az,bx,bz,mat));a=previous=n
 h+=['static const u16 townWallSegments[][7]={'+','.join('{'+','.join(map(str,v))+'}' for v in segments)+'};']
 # Caller maps native piece IDs to its compact piece table.
 report=dict(reference='https://drelvak.pages.dev/diablo-first-person/screenshots/tristram.jpg',buildings=[dict(name=n,bounds=[x,z,xx,zz],axis=a,eave=e,rise=r) for n,x,z,xx,zz,a,e,r in specs],materials=materials,wall_segments=len(segments),scenery_instances=len(scenery),scenery_frames=len(sprite_rows),scenery_bytes=sum(v[1] for v in sprite_rows),well_bounds=[60,70,62,72],limitations=['Cathedral uses cathedral_render.inc; trees and rocks use complete native composites.','Roof height/orientation are a manual adaptation of source art, not Drelvak code.'])
 (R/'campaign/town-geometry.json').write_text(json.dumps(report,indent=2)+'\n')
 h+=['static const short townRockProps[][3]={'+','.join('{%d,%d,%d}'%v for v in rocks)+'};']
 from build_native_props import build as build_native_props
 native_props,native_report=build_native_props(images,grid,building_ids,files['town.sol'],lut,add,fast)
 h+=native_props
 (R/'campaign/native-props.json').write_text(json.dumps(native_report,indent=2)+'\n')
 return h,ground
