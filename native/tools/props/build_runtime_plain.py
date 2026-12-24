"""Offline scalar baker for the retained dungeon props and approved well.

The town's native trees/rocks do not use legacy model slots 0..3 or 8.
Only those unused slots are empty; chest/barrel/crate/well retain source meshes.
"""
from pathlib import Path
import json,struct,math,re
from PIL import Image
R=Path(__file__).resolve().parents[2];P=R/'source_assets/props_review';O=R/'build/approved-props';O.mkdir(parents=True,exist_ok=True)
names=['tree-bare','tree-autumn','rock-small','rock-large','chest-large-closed','chest-large-open','barrel','crate','stump','well']
colors=[(8,8,8),(32,24,16),(64,40,24),(96,56,24),(128,96,48),(48,48,48),(80,80,72),(120,120,104)]
def arr(text,name):return list(map(int,re.findall(r'-?\d+',re.search(r'\b'+name+r'\[[^=]*=\s*\{(.*?)\};',text,re.S)[1])))
town=(R/'campaign/town_assets.h').read_text();tp=arr(town,'townPalette')
def rgb(p):return [tuple((c>>s&31)*255/31 for s in (0,5,10)) for c in p]
trgb=rgb(tp);masonry=R/'source_assets/cathedral_brick_review'
stone=[trgb[i] for i in json.loads((masonry/'mapping.json').read_text())['palette_indices']]
stone=[tuple(min(255,c*1.15) for c in color) for color in stone]
bits=(masonry/'stone-candidate.3bpp').read_bytes();tile=[((bits[i*3//8]|((bits[i*3//8+1] if i*3//8+1<len(bits) else 0)<<8))>>(i*3%8))&7 for i in range(1024)]
water=json.loads((R/'source_assets/well/water-reference.json').read_text());blue=water['blue_rgb'];pattern=water['indices'];yellow=[(56,40,8),(88,64,16),(120,96,24),(152,128,40)]
# The well uses the rebuilt masonry tile and water pattern. Unused vegetation is never sampled.
textures=[None if n in ('stone','foliage') else Image.open(P/(n+'.png')).convert('RGBA') for n in json.loads((P/'material-order.json').read_text())[:7]]
textures += [Image.new('RGBA',(1,1),colors[i]+(255,)) for i in (6,0,3)]
def nearest(c,p,start=0,end=None):return min(range(start,len(p) if end is None else end),key=lambda i:sum((c[k]-p[i][k])**2 for k in range(3)))
def mesh(n,unit):
 if n!='well':
  b=(P/'meshes'/(n+'.p3d')).read_bytes();_,nv,nf=struct.unpack_from('<4sHH',b);values=struct.unpack_from('<'+'h'*nv*3,b,8);v=[tuple(values[i+k]*unit/256 for k in range(3)) for i in range(0,len(values),3)];faces=[]
  for i in range(nf):
   a=8+nv*6+i*13;faces.append((struct.unpack_from('<3H',b,a),[tuple(b[a+6+j*2+k]/255 for k in range(2)) for j in range(3)],b[a+12]))
  return v,faces
 b=(R/'source_assets/well/Well-8Color-Review.glb').read_bytes();size=struct.unpack_from('<I',b,12)[0];doc=json.loads(b[20:20+size]);off=20+size;size=struct.unpack_from('<I',b,off)[0];buf=b[off+8:off+8+size]
 assert all(set(node)<={'mesh','name'} for node in doc['nodes']), 'Explicit transform support required for changed GLB'
 def read(i):
  a=doc['accessors'][i];view=doc['bufferViews'][a['bufferView']];typ={5126:'f',5123:'H'}[a['componentType']];count={'SCALAR':1,'VEC2':2,'VEC3':3}[a['type']];stride=view.get('byteStride',struct.calcsize(typ)*count)
  return [struct.unpack_from('<'+typ*count,buf,view.get('byteOffset',0)+a.get('byteOffset',0)+j*stride) for j in range(a['count'])]
 v=[];faces=[]
 for primitive in doc['meshes'][0]['primitives']:
  interior='interior' in doc['materials'][primitive['material']]['name'];base=len(v)
  v += [(x*unit,-z*unit,(.45 if interior else y)*unit) for x,y,z in read(primitive['attributes']['POSITION'])]
  uv=read(primitive['attributes']['TEXCOORD_0']);indices=[x[0] for x in read(primitive['indices'])]
  for i in range(0,len(indices),3):
   tri=indices[i:i+3];faces.append((tuple(base+j for j in tri),[uv[j] for j in tri],8 if interior else 0))
 return v,faces

def bake(v,faces,elev,yaw,well,unit):
 e=math.radians(elev);a=yaw*math.pi/4
 side=[x*math.cos(a)-y*math.sin(a) for x,y,z in v];fw=[x*math.sin(a)+y*math.cos(a) for x,y,z in v]
 xy=[(side[i]/4,(-fw[i]*math.sin(e)-v[i][2]*math.cos(e))/4) for i in range(len(v))];depth=[fw[i]*math.cos(e)-v[i][2]*math.sin(e) for i in range(len(v))]
 lo=[math.floor(min(p[k] for p in xy))-1 for k in (0,1)];hi=[math.ceil(max(p[k] for p in xy))+2 for k in (0,1)];w,h=hi[0]-lo[0],hi[1]-lo[1];xy=[(x-lo[0],y-lo[1]) for x,y in xy]
 canvas=[15]*(w*h);zb=[math.inf]*(w*h)
 for face,uv,mat in faces:
  p=[xy[i] for i in face];den=(p[1][1]-p[2][1])*(p[0][0]-p[2][0])+(p[2][0]-p[1][0])*(p[0][1]-p[2][1])
  if abs(den)<1e-8:continue
  aa=[v[face[1]][k]-v[face[0]][k] for k in range(3)];bb=[v[face[2]][k]-v[face[0]][k] for k in range(3)];normal=[aa[1]*bb[2]-aa[2]*bb[1],aa[2]*bb[0]-aa[0]*bb[2],aa[0]*bb[1]-aa[1]*bb[0]];shade=.78+.22*abs(normal[2])/(math.sqrt(sum(c*c for c in normal))+1e-10);tex=textures[mat]
  for yy in range(max(0,math.floor(min(p[i][1] for i in range(3)))),min(h,math.ceil(max(p[i][1] for i in range(3)))+1)):
   for xx in range(max(0,math.floor(min(p[i][0] for i in range(3)))),min(w,math.ceil(max(p[i][0] for i in range(3)))+1)):
    x,y=xx+.5,yy+.5;b0=((p[1][1]-p[2][1])*(x-p[2][0])+(p[2][0]-p[1][0])*(y-p[2][1]))/den;b1=((p[2][1]-p[0][1])*(x-p[2][0])+(p[0][0]-p[2][0])*(y-p[2][1]))/den;b2=1-b0-b1
    if min(b0,b1,b2)<0:continue
    bs=(b0,b1,b2);d=sum(bs[k]*depth[face[k]] for k in range(3));at=yy*w+xx
    if d>=zb[at]:continue
    u,t=[sum(bs[k]*uv[k][j] for k in range(3)) for j in (0,1)]
    if not well:
     rgba=tex.getpixel((min(tex.width-1,int((u%1)*tex.width)),min(tex.height-1,int(((1-t)%1)*tex.height))))
     if rgba[3]<128:continue
    if well:
     if mat==8:
      wx,wy=[sum(bs[k]*v[face[k]][j] for k in range(3)) for j in (0,1)];ix=8+pattern[max(0,min(3,int((wy+unit)/(2*unit)*4)))][max(0,min(7,int((wx+unit)/(2*unit)*8)))]
     else:ix=tile[(int(t*15.5)%32)*32+int(u*15.5)%32]
    else:ix=nearest(tuple(c*shade for c in rgba[:3]),colors)
    canvas[at]=ix;zb[at]=d
 used=[i for i,c in enumerate(canvas) if c!=15];x0=min(i%w for i in used);x1=max(i%w for i in used)+1;y0=min(i//w for i in used);y1=max(i//w for i in used)+1
 rows=[canvas[y*w+x0:y*w+x1] for y in range(y0,y1)]
 if (x1-x0)&1:rows=[r+[15] for r in rows]
 return rows,-lo[0]-x0,-lo[1]-y0
pixels=[];bounds=[];offsets=[];frames=[(0,0,0,0,0,0)]*320;heights=[0]*10
for model,unit in [(4,80),(5,80),(6,110),(7,96),(9,235)]:
 v,faces=mesh(names[model],unit);heights[model]=round(max(p[2] for p in v))
 for ei,elev in enumerate((44,) if model==9 else (20,32,44,56)):
  for yaw in range(1 if model==9 else 8):
   rows,ax,ay=bake(v,faces,elev,yaw,model==9,unit);w,h=len(rows[0]),len(rows);off=len(pixels);bo=len(bounds)
   for row in rows:
    used=[i for i,c in enumerate(row) if c!=15];b0=min(used) if used else 0;b1=max(used)+1 if used else 0;bounds.extend([b0,b1]);offsets.append(len(pixels)-off);part=row[b0:b1]
    if len(part)&1:part.append(15)
    pixels.extend(part[i]|part[i+1]<<4 for i in range(0,len(part),2))
   frame=(off,bo,w,h,ax,ay)
   if model==9:frames[9*32:10*32]=[frame]*32
   else:frames[model*32+ei*8+yaw]=frame
   if yaw==0 and elev in (32,44):
    pal=stone+blue+[(0,0,0)]*4 if model==9 else colors+[(0,0,0)]*8
    im=Image.new('RGBA',(w,h));im.putdata([tuple(int(c) for c in pal[i])+(0 if i==15 else 255,) for row in rows for i in row]);im.save(O/(names[model]+'.png'))
 print(names[model],len(pixels),flush=True)
world=(R/'assets.h').read_text();light=next(p.read_text() for p in R.glob('*.h') if re.search(r'\bshades\[16\]',p.read_text()));luts=[]
for palette,shades in [(arr(world,'palette'),arr(light,'shades')),(tp,arr(town,'townShades'))]:
 rgbpal=rgb(palette);indices=[nearest(c,rgbpal) for c in colors]
 for shade in range(16):luts.extend(shades[shade*256+i] or 167 for i in indices)
bright=[nearest(c,trgb,1,168) for c in stone];water_luts=[]
for watercolors in (blue,yellow):water_luts.extend(bright+[nearest(c,trgb,1,143) for c in watercolors]+[167]*4)
def emit(typ,name,values,dims='[]'):return 'static const '+typ+' '+name+dims+'={'+','.join(map(str,values))+'};'
h=['/* Scalar source-mesh baker: legacy town vegetation slots are unused. */','typedef struct {unsigned pixels,bounds;u16 w,h;short ax,ay;} ApprovedPropFrame;',emit('u8','approvedWellLut',water_luts,'[2][16]'),emit('u8','approvedPropPixels',pixels),emit('u8','approvedPropBounds',bounds),emit('u16','approvedPropRows',offsets),emit('u16','approvedPropHeights',heights),emit('u8','approvedPropLut',luts,'[2][16][8]'),'static const ApprovedPropFrame approvedPropFrames[]={'+','.join('{'+','.join(map(str,f))+'}' for f in frames)+'};']
(R/'campaign/approved_props.h').write_text('\n'.join(h)+'\n')
(R/'campaign/approved-props.json').write_text(json.dumps(dict(builder='scalar offline',active_models=[names[i] for i in (4,5,6,7,9)],pixels=len(pixels),frames=len(frames),well_elevation=44),indent=2)+'\n')
