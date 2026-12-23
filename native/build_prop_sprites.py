"""Prop sprites from the original object art, re-projected to this camera.

Objects\\Barrel.CEL is drawn for Diablo's 30-degree view. It is rebuilt
here as a textured lathe whose surface samples the original pixels through
Diablo's projection, then rendered orthographically for this game's camera.
(The chest and the sarcophagus are real 3D boxes instead:
build_chest_textures.py and build_sarc_textures.py.)

The camera is close, so the angle an object is seen from depends on its
distance: about 42 degrees at the hero, 24 two tiles ahead and 14 at the edge
of the light. The barrel is rendered for ELEVATIONS view angles; it is
round, so one view per angle serves every yaw. The game picks the nearest
angle from the camera-to-object ray. Breaking
barrel frames (debris on the ground) are kept as drawn. The original idle
frame is also stored unchanged for the fixed 2D barrel renderer.

Units are native sprite pixels (one pixel = 4.9 world units at spriteScale).
"""
from pathlib import Path
import argparse,struct,re,hashlib,json,math
import numpy as np
R=Path(__file__).resolve().parent
ELEVATIONS=(16,22,29,38,50)     # degrees; bin edges are the midpoints
# Distant (low-angle) views are drawn small, so they are stored at reduced
# resolution, in sixteenths of a native pixel (16 = full).
RESOLUTION=(10,12,14,16,16)
D_SIN,D_COS=0.5,math.sqrt(3)/2   # Diablo: 2:1 ground, 30 degrees
DIRS=16
CANVAS=160;ORIGIN=(80,120)       # anchor (ground centre) inside the render canvas

def cel_frames(data,width):
 n=struct.unpack_from('<I',data)[0];out=[]
 for f in range(1,n+1):
  a,b=struct.unpack_from('<II',data,4*f);s=data[a:b];i=struct.unpack_from('<H',s)[0];p=[]
  while i<len(s):
   c=s[i];i+=1
   if c>=128:p.extend([-1]*(256-c))
   else:p.extend(s[i:i+c]);i+=c
  h=len(p)//width;img=np.array(p,dtype=np.int16).reshape(h,width)[::-1]
  if h<96:img=np.vstack([np.full((96-h,width),-1,np.int16),img])
  out.append(img)
 return out

def sample(src,sx,sy,hit):
 """Nearest source pixel; a transparent miss takes the nearest opaque pixel
 within two pixels (face edges in the art are not exact)."""
 h,w=src.shape;out=np.full(sx.shape,-1,np.int16)
 ix=np.floor(sx).astype(int);iy=np.floor(sy).astype(int)
 for r in range(3):
  offs=[(dx,dy) for dx in range(-r,r+1) for dy in range(-r,r+1) if max(abs(dx),abs(dy))==r]
  for dx,dy in offs:
   need=hit&(out<0)
   if not need.any():return out
   x=np.clip(ix+dx,0,w-1);y=np.clip(iy+dy,0,h-1)
   v=src[y,x];take=need&(v>=0)&(ix+dx>=0)&(ix+dx<w)&(iy+dy>=0)&(iy+dy<h)
   out[take]=v[take]
 return out

def rays(yaw,elev,res=16):
 """World-space start and direction for every canvas pixel (orthographic)."""
 s,c=math.sin(yaw),math.cos(yaw);SIN_P,COS_P=math.sin(math.radians(elev)),math.cos(math.radians(elev))
 ys,xs=np.mgrid[0:CANVAS,0:CANVAS].astype(np.float64)
 k=16/res;side=(xs+0.5-ORIGIN[0])*k;sy=(ys+0.5-ORIGIN[1])*k
 T0=-200.0
 fw=-sy*SIN_P+T0*COS_P;Y=-sy*COS_P-T0*SIN_P
 X=side*c+fw*s;Z=-side*s+fw*c
 d=np.array([COS_P*s,-SIN_P,COS_P*c])  # d(fw)=COS_P, d(Y)=-SIN_P per unit t
 return np.stack([X,Y,Z],-1),d

def lathe(src,cx,cy,ht,radius,elev,res):
 """Barrel: surface of revolution with radius(height); sampled with the
 view aligned to the drawing (the shape is round)."""
 P,d=rays(0.0,elev,res)
 n=900;ts=np.linspace(0,400,n)
 best=np.full(P.shape[:2],np.inf);top=np.zeros(P.shape[:2],bool)
 for t in ts:
  Q=P+t*d;Y=Q[...,1];r=np.hypot(Q[...,0],Q[...,2])
  inside=(Y>=0)&(Y<=ht)&(r<=np.interp(Y,np.arange(len(radius)),radius))&~np.isfinite(best)
  best[inside]=t;top|=inside&(Y>ht-0.7)
 hit=np.isfinite(best);Q=P+np.where(hit,best,0)[...,None]*d
 # Our yaw 0 looks along +z: side=X, forward=Z.
 sx=cx+Q[...,0];sy=cy-Q[...,2]*D_SIN-Q[...,1]*D_COS
 return np.where(hit,sample(src,sx,sy,hit),-1)

def crop(img):
 assert not ((img[0]>=0).any() or (img[-1]>=0).any() or (img[:,0]>=0).any() or (img[:,-1]>=0).any()),'canvas clips'
 return img,ORIGIN[0],ORIGIN[1]

def main():
 ap=argparse.ArgumentParser();ap.add_argument('mpq',nargs='?');args=ap.parse_args()
 names={'barrel':r'Objects\Barrel.CEL','chest':r'Objects\Chest1.CEL','sarc':r'Objects\Sarc.CEL'}
 files={k:R/'reference'/(v.split('\\')[-1]) for k,v in names.items()}
 if args.mpq:
  from build_monsters import read_mpq,mpyq
  archive=mpyq.MPQArchive(args.mpq,listfile=False)
  for k,v in names.items():files[k].write_bytes(read_mpq(archive,v))
 data={k:files[k].read_bytes() for k in names}
 barrel=cel_frames(data['barrel'],96)
 sprites=[]  # (pixels int16 array, anchor x, anchor y)
 # Barrel: radius per height from the silhouette at each height's row.
 b0=barrel[0];cx,cy=45.5,82.5;body=(b0>0)
 rows=[];ht=36.5
 for h in range(int(ht)+1):
  y=int(round(cy-h*D_COS));xs=np.nonzero(body[y])[0]
  rows.append(max(abs(xs.min()-cx),abs(xs.max()+1-cx)) if len(xs) else 0)
 for e,r in zip(ELEVATIONS,RESOLUTION):
  sprites.append(crop(lathe(b0,cx,cy,ht,np.array(rows,float),e,r))+(r,))
 for f in barrel[1:]:
  sprites.append((f,ANCHOR_BREAK[0],ANCHOR_BREAK[1],16))
 # Keep the original silhouette and painted shading; no lathe or angle bins.
 original_idle=len(sprites)
 sprites.append((barrel[0],ANCHOR_BREAK[0],ANCHOR_BREAK[1],16))
 pal=(R/'L1.PAL').read_bytes();raw=re.search(r'palette\[.*?=\s*\{([^}]+)',(R/'assets.h').read_text())[1]
 colors=[tuple(((v>>k)&31)*255//31 for k in (0,5,10)) for v in map(int,raw.split(','))]
 mapping=[min(range(168),key=lambda j:sum((colors[j][k]-pal[3*i+k])**2 for k in range(3))) for i in range(256)]
 E=len(ELEVATIONS);pixels=[];table=[];bounds=[]
 for idx,(img,ax,ay,res) in enumerate(sprites):
  breaking=E<=idx<E+8
  ys,xs=np.nonzero(img>=0);x0,x1,y0,y1=xs.min(),xs.max()+1,ys.min(),ys.max()+1
  cut=img[y0:y1,x0:x1]
  table.append((len(pixels),len(bounds),x1-x0,y1-y0,ax-x0,ay-y0,res))
  for row in cut:
   o=np.nonzero(row>=0)[0];bounds.append((o[0],o[-1]+1) if len(o) else (0,0))
   # 255 transparent; 254 marks the breaking barrel's floor shadow.
   pixels.extend(255 if v<0 else 254 if (breaking and v==0) else mapping[v] for v in row)
 assert len(bounds)<65536,len(bounds)
 n=len(ELEVATIONS)
 edges=[math.tan(math.radians((a+b)/2)) for a,b in zip(ELEVATIONS,ELEVATIONS[1:])]
 lines=['/* Generated by build_prop_sprites.py from Objects\\\\Barrel.CEL. */',
  f'#define PROP_SPRITE_ELEVATIONS {n}',
  '#define PROP_SPRITE_BARREL 0',f'#define PROP_SPRITE_BREAK {n}',
  f'#define PROP_SPRITE_BARREL_2D {original_idle}',
  f'#define PROP_SPRITE_SHADOW_COLOR {mapping[0]}',
  '/* tan of each bin edge, x1000: bin i covers view angles below edge i. */',
  f'static const u16 propSpriteElevationEdges[{n-1}]={{'+','.join(str(round(t*1000)) for t in edges)+'};',
  '/* res: stored pixels per native pixel, in sixteenths. */',
  'typedef struct { unsigned offset; u16 bounds; u8 w,h,ax,ay,res; } PropSprite;',
  f'static const PropSprite propSprites[{len(table)}]={{'+','.join('{%d,%d,%d,%d,%d,%d,%d}'%t for t in table)+'};',
  f'static const u8 propSpriteBounds[{2*len(bounds)}]={{'+','.join(f'{a},{b}' for a,b in bounds)+'};',
  f'static const u8 propSpritePixels[{len(pixels)}]={{'+','.join(map(str,pixels))+'};']
 (R/'prop_sprites.h').write_text('\n'.join(lines)+'\n')
 (R/'prop-sprites-manifest.json').write_text(json.dumps(dict(sources={k:dict(path=v,sha256=hashlib.sha256(data[k]).hexdigest()) for k,v in names.items()},
  dirs=DIRS,elevations=ELEVATIONS,sprites=len(table),pixel_bytes=len(pixels),barrel_runtime=dict(mode='original-2d',frame=original_idle,source_frame=0,anchor=ANCHOR_BREAK)),indent=2)+'\n')
 np.save('/tmp/prop_sprites_preview.npy',np.array([0]))
 print('prop sprites',len(table),'bytes',len(pixels))
 return sprites,mapping
ANCHOR_BREAK=(45,82)
if __name__=='__main__':main()
