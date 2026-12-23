"""Bake approved meshes to bounded 4bpp sprites; no runtime 3D geometry cost."""
from pathlib import Path
import json,struct,re,math
import numpy as np
from PIL import Image
R=Path(__file__).resolve().parents[2];P=R/'source_assets/props_review';O=R/'build/approved-props';O.mkdir(parents=True,exist_ok=True)
colors=np.array([(8,8,8),(32,24,16),(64,40,24),(96,56,24),(128,96,48),(48,48,48),(80,80,72),(120,120,104)],dtype=float)
names=['tree-bare','tree-autumn','rock-small','rock-large','chest-large-closed','chest-large-open','barrel','crate','stump','well']
units=[160,160,100,100,80,80,110,96,160,235]
# Reuse the cathedral's exact 8-colour tile and current runtime palette.
masonry=R/'source_assets/cathedral_brick_review'
well_stone_indices=json.loads((masonry/'mapping.json').read_text())['palette_indices']
town_palette=list(map(int,re.search(r'townPalette\[168\]=\{([^}]+)',(R/'campaign/town_assets.h').read_text())[1].split(',')))
well_stone=np.array([[(town_palette[i]>>b&31)*255/31 for b in (0,5,10)] for i in well_stone_indices])
raw=(masonry/'stone-candidate.3bpp').read_bytes()
well_tile=np.array([((raw[i*3//8] | ((raw[i*3//8+1] if i*3//8+1<len(raw) else 0)<<8))>>(i*3%8))&7 for i in range(1024)]).reshape(32,32)
water_reference=json.loads((R/'source_assets/well/water-reference.json').read_text())
well_blue=np.array(water_reference['blue_rgb'])
well_water_pattern=np.array(water_reference['indices'],dtype=np.uint8)
well_yellow=np.array([(56,40,8),(88,64,16),(120,96,24),(152,128,40)])
well_stone=np.minimum(255,well_stone*1.15)
well_colors=np.concatenate([well_stone,well_blue,np.zeros((4,3))])
textures=[np.array(Image.open(P/(n+'.png')).convert('RGBA')) for n in json.loads((P/'material-order.json').read_text())[:7]]
textures += [np.array([[list(colors[i])+[255]]],dtype=np.uint8) for i in (6,0,3)]
def model(n,unit):
 if n=='well':
  import trimesh
  scene=trimesh.load(R/'source_assets/well/Well-8Color-Review.glb');vs=[];fs=[];uvs=[];mats=[]
  for node in scene.graph.nodes_geometry:
   tr,key=scene.graph[node];m=scene.geometry[key];v=trimesh.transform_points(m.vertices,tr);v=v[:,[0,2,1]];v[:,1]*=-1
   if 'interior' in m.visual.material.name:v[:,2]=.45
   fs.extend(m.faces+len(vs));vs.extend(v);uvs.extend(m.visual.uv[m.faces]);mats.extend([8 if 'interior' in m.visual.material.name else 0]*len(m.faces))
  return np.array(vs)*unit,np.array(fs),np.array(uvs),mats
 b=(P/'meshes'/(n+'.p3d')).read_bytes();_,nv,nf=struct.unpack_from('<4sHH',b);v=np.array(struct.unpack_from('<'+'h'*nv*3,b,8)).reshape(-1,3)*unit/256;fs=[];uv=[];mats=[]
 for i in range(nf):
  at=8+nv*6+i*13;fs.append(struct.unpack_from('<3H',b,at));uv.append(np.array(list(b[at+6:at+12])).reshape(3,2)/255);mats.append(b[at+12])
 return v,np.array(fs),np.array(uv),mats
pixels=bytearray();bounds=[];offsets=[];frames=[];heights=[]
for n,unit in zip(names,units):
 v,faces,uvs,mats=model(n,unit);heights.append(round(v[:,2].max()));previews=[]
 single_elevation=n in ("rock-small","rock-large","well");frame_start=len(frames)
 for elev in ((44,) if single_elevation else (20,32,44,56)):
  e=math.radians(elev)
  for yaw in range(8):
   # Eight identical radial well segments: share all azimuths, keep elevation.
   if n=="well" and yaw:
    frames.append(frames[-1])
    if elev==(44 if single_elevation else 32):previews.append(previews[-1])
    continue
   a=yaw*math.pi/4;side=v[:,0]*math.cos(a)-v[:,1]*math.sin(a);fw=v[:,0]*math.sin(a)+v[:,1]*math.cos(a)
   xy=np.stack([side/4,(-fw*math.sin(e)-v[:,2]*math.cos(e))/4],1);depth=fw*math.cos(e)-v[:,2]*math.sin(e)
   lo=np.floor(xy.min(0)).astype(int)-1;hi=np.ceil(xy.max(0)).astype(int)+2;w,h=hi-lo;xy-=lo
   canvas=np.full((h,w),15,np.uint8);zb=np.full((h,w),np.inf)
   for f,uv,mat in zip(faces,uvs,mats):
    p=xy[f];l=np.maximum(0,np.floor(p.min(0)).astype(int));u=np.minimum([w,h],np.ceil(p.max(0)).astype(int)+1)
    yy,xx=np.mgrid[l[1]:u[1],l[0]:u[0]];x=xx+.5;y=yy+.5
    den=(p[1,1]-p[2,1])*(p[0,0]-p[2,0])+(p[2,0]-p[1,0])*(p[0,1]-p[2,1])
    if abs(den)<1e-8:continue
    b0=((p[1,1]-p[2,1])*(x-p[2,0])+(p[2,0]-p[1,0])*(y-p[2,1]))/den;b1=((p[2,1]-p[0,1])*(x-p[2,0])+(p[0,0]-p[2,0])*(y-p[2,1]))/den;b2=1-b0-b1
    d=b0*depth[f[0]]+b1*depth[f[1]]+b2*depth[f[2]];mask=(b0>=0)&(b1>=0)&(b2>=0)&(d<zb[yy,xx]);t=textures[mat]
    uvv=b0[:,:,None]*uv[0]+b1[:,:,None]*uv[1]+b2[:,:,None]*uv[2];tx=np.minimum(t.shape[1]-1,(uvv[:,:,0]%1*t.shape[1]).astype(int));ty=np.minimum(t.shape[0]-1,((1-uvv[:,:,1])%1*t.shape[0]).astype(int));rgba=t[ty,tx];mask&=rgba[:,:,3]>=128
    norm=np.cross(v[f[1]]-v[f[0]],v[f[2]]-v[f[0]]);shade=.78+.22*abs(norm[2])/(np.linalg.norm(norm)+1e-10)
    ix=((rgba[:,:,:3,None].transpose(0,1,3,2)*shade-colors)**2).sum(3).argmin(2)
    if n=='well':
     if mat==8:
      wx=b0*v[f[0],0]+b1*v[f[1],0]+b2*v[f[2],0];wy=b0*v[f[0],1]+b1*v[f[1],1]+b2*v[f[2],1]
      # Sample source water detail during baking; no runtime texture cost.
      ix=8+well_water_pattern[np.clip(((wy+unit)/(2*unit)*4).astype(int),0,3),np.clip(((wx+unit)/(2*unit)*8).astype(int),0,7)]
     else:ix=well_tile[(uvv[:,:,1]*15.5).astype(int)%32,(uvv[:,:,0]*15.5).astype(int)%32]
    canvas[yy[mask],xx[mask]]=ix[mask];zb[yy[mask],xx[mask]]=d[mask]
   sy,sx=np.where(canvas!=15);assert len(sx);x0,x1=sx.min(),sx.max()+1;y0,y1=sy.min(),sy.max()+1;canvas=canvas[y0:y1,x0:x1];h,w=canvas.shape
   if w&1:canvas=np.pad(canvas,((0,0),(0,1)),constant_values=15);w+=1
   assert w<256 and h<256
   off=len(pixels);bo=len(bounds)
   for row in canvas:
    occupied=np.flatnonzero(row!=15);b0=int(occupied.min()) if len(occupied) else 0;b1=int(occupied.max()+1) if len(occupied) else 0
    bounds.extend([b0,b1]);offsets.append(len(pixels)-off);r=row[b0:b1].tolist()
    if len(r)&1:r.append(15)
    pixels.extend(r[i]|r[i+1]<<4 for i in range(0,len(r),2))
   frames.append((off,bo,w,h,int(-lo[0]-x0),int(-lo[1]-y0)))
   if elev==(44 if single_elevation else 32):
    rgba=np.zeros((h,w,4),np.uint8);ok=canvas!=15;rgba[ok,:3]=(well_colors if n=="well" else colors)[canvas[ok]];rgba[ok,3]=255;previews.append(Image.fromarray(rgba))
 if single_elevation:frames.extend(frames[frame_start:]*3)
 sheet=Image.new('RGBA',(sum(i.width for i in previews)+7*4,max(i.height for i in previews)),(0,0,0,0));x=0
 for im in previews:sheet.paste(im,(x,sheet.height-im.height));x+=im.width+4
 sheet.resize((sheet.width*3,sheet.height*3),Image.Resampling.NEAREST).save(O/(n+'.png'))
 print(n,len(pixels),flush=True)
def array(text,name):return list(map(int,re.findall(r'\d+',re.search(r'\b'+name+r'\[[^=]*=\s*\{(.*?)\};',text,re.S)[1])))
town=(R/'campaign/town_assets.h').read_text();world=(R/'assets.h').read_text();light=(R/'lighting.h').read_text() if (R/'lighting.h').exists() else ''
# shade table is generated in assets.h or floor_assets.h; find its definition.
for f in R.glob('*.h'):
 if re.search(r'\bshades\[16\]',f.read_text()):light=f.read_text();break
luts=[]
for p,s in [(array(world,'palette'),array(light,'shades')),(array(town,'townPalette'),array(town,'townShades'))]:
 rgb=np.array([[(v>>b&31)*255/31 for b in (0,5,10)] for v in p]);ix=((colors[:,None,:]-rgb[None,:,:])**2).sum(2).argmin(1);lut=np.array(s).reshape(16,256)[:,ix];lut[lut==0]=167;luts.extend(lut.flat)
# Only the four water entries change with the quest. Well stone uses a
# 15% brighter target remapped to existing colours; cathedral is unchanged.
water_luts=[];tp=array(town,'townPalette');trgb=np.array([[(v>>b&31)*255/31 for b in (0,5,10)] for v in tp])
well_bright_indices=1+((well_stone[:,None,:]-trgb[None,1:168,:])**2).sum(2).argmin(1)
for water_colors in (well_blue,well_yellow):
 indices=1+((water_colors[:,None,:]-trgb[None,1:143,:])**2).sum(2).argmin(1)
 water_luts.extend(list(well_bright_indices)+list(indices)+[167]*4)
scenery=[tuple(map(int,re.findall(r'\d+',q))) for q in re.findall(r'\{([^{}]+)\}',re.search(r'townScenery\[.*?=\s*\{(.*?)\};',town,re.S)[1])]
treeids=set(map(int,re.findall(r'case (\d+):',(R/'campaign/town_layout.inc').read_text())))-{1,3};trees={(x,z):f for x,z,f in scenery if f in treeids};instances=[]
while trees:
 seed=next(iter(trees));pending=[seed];group=[]
 while pending:
  p=pending.pop()
  if p not in trees:continue
  f=trees.pop(p);group.append((*p,f));x,z=p;pending +=[(x-1,z),(x+1,z),(x,z-1),(x,z+1)]
 x=min(p[0] for p in group);z=max(p[1] for p in group)
 if ((x//2+z//2)&1)==0:instances.append((x*256+128,z*256+128,0 if group[0][2] in (38,40,61) else 1))
for x,z,f in scenery:
 if f==3:instances.append((x*256+128,z*256+128,8))
# Native rock anchors survive the legacy scenery crop (including low rocks).
rock_match=re.search(r"townRockProps\[.*?=\s*\{(.*?)\};",town,re.S)
assert rock_match, "Rebuild town assets before baking props"
instances.extend(tuple(map(int,re.findall(r"-?\d+",q))) for q in re.findall(r"\{([^{}]+)\}",rock_match[1]))
def emit(typ,name,vals,dims=''):return 'static const '+typ+' '+name+dims+'={'+','.join(map(str,vals))+'};'
h=['/* Generated from reviewed P3D meshes and approved well GLB. */','typedef struct {unsigned pixels,bounds;u16 w,h;short ax,ay;} ApprovedPropFrame;',emit('u8','approvedWellLut',water_luts,'[2][16]'),emit('u8','approvedPropPixels',pixels,'[]'),emit('u8','approvedPropBounds',bounds,'[]'),emit('u16','approvedPropRows',offsets,'[]'),emit('u16','approvedPropHeights',heights,'[]'),emit('u8','approvedPropLut',luts,'[2][16][8]'),'static const ApprovedPropFrame approvedPropFrames[]={'+','.join('{'+','.join(map(str,f))+'}' for f in frames)+'};','static const short approvedTownProps[][3]={'+','.join('{'+','.join(map(str,p))+'}' for p in instances)+'};']
(R/'campaign/approved_props.h').write_text('\n'.join(h)+'\n');(R/'campaign/approved-props.json').write_text(json.dumps(dict(models=names,single_elevation_degrees={"rock-small":44,"rock-large":44,"well":44},frames=len(frames),pixels=len(pixels),bounds=len(bounds),row_offsets=len(offsets)*2,instances=len(instances),palette_colors=8,well_triangles=54,well_extra_texture_bytes=0,well_stone="cathedral tile, 2x pattern, 15% brightness target quantized to existing palette",well_water="shared geometry, blue/yellow lookup, raised inset surface"),indent=2)+'\n')
