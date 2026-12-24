"""Extract source object surfaces and pack a shared eight-colour review atlas.
Run in the repository; needs original MPQ for the town tree reference only.
These candidates are NOT referenced by the ROM build.
"""
from pathlib import Path
import sys,re,struct,json,hashlib
import numpy as np
from PIL import Image
R=Path(__file__).resolve().parents[2];sys.path[:0]=[str(R),str(R/'tools'),str(R/'tools/vendor/mpyq')]
from build_prop_sprites import cel_frames,sample
from extract_assets import read_mpq,tile_frame
import mpyq
P=R/'source_assets/props_review';O=R/'build/prop-review';O.mkdir(parents=True,exist_ok=True)
palette=[(8,8,8),(32,24,16),(64,40,24),(96,56,24),(128,96,48),(48,48,48),(80,80,72),(120,120,104)]
(P/'palette.bgr555').write_bytes(struct.pack('<8H',*[sum((v>>3)<<s for v,s in zip(c,(0,5,10))) for c in palette]))
original=np.frombuffer((R/'L1.PAL').read_bytes(),np.uint8).reshape(256,3)
def save(name,im):
 rgba=np.asarray(im.convert('RGBA'));rgb=rgba[:,:,:3].astype(int);a=rgba[:,:,3];colors=np.array(palette)
 ix=((rgb[:,:,None,:]-colors)**2).sum(3).argmin(2).astype(np.uint8)
 data=np.dstack([colors[ix].astype(np.uint8),a]);Image.fromarray(data).save(P/f'{name}.png')
 bits=0;nb=0;packed=bytearray()
 for v in ix.flat:
  bits|=int(v)<<nb;nb+=3
  while nb>=8:packed.append(bits&255);bits>>=8;nb-=8
 if nb:packed.append(bits&255)
 (P/f'{name}.3bpp').write_bytes(packed)
 if (a==0).any(): (P/f'{name}.mask').write_bytes(np.packbits(a>0,bitorder='little').tobytes())
 return dict(name=name,width=im.width,height=im.height,texture_bytes=len(packed),mask_bytes=(im.width*im.height//8 if (a==0).any() else 0))
records=[]
# Reuse approved repeating stone/wood patterns, mapped once to this prop palette.
for name in ['wood']:
 records.append(save(name,Image.open(R/f'source_assets/town_lower/{name}-8.png')))
if '--active-only' in sys.argv:
 archive=mpyq.MPQArchive(sys.argv[1],listfile=False)
 for item in ('Barrel.CEL','Chest3.CEL'):
  (P/item).write_bytes(read_mpq(archive,'Objects'+chr(92)+item))
barrel=cel_frames((P/'Barrel.CEL').read_bytes(),96)[0]
chest=cel_frames((P/'Chest3.CEL').read_bytes(),96)[0]
# Original projected chest parallelograms, avoiding the black outline.
def surface(src,quad,size=(32,32)):
 yy,xx=np.mgrid[:size[1],:size[0]];u=(xx+.5)/size[0];v=(yy+.5)/size[1]
 q=np.array(quad);xy=(1-u)[...,None]*(1-v)[...,None]*q[0]+u[...,None]*(1-v)[...,None]*q[1]+u[...,None]*v[...,None]*q[2]+(1-u)[...,None]*v[...,None]*q[3]
 idx=sample(src,xy[:,:,0],xy[:,:,1],np.ones(u.shape,bool));return Image.fromarray(original[idx.clip(0)])
records.append(save('chest-front',surface(chest,[(32,68),(54,79),(54,89),(32,78)])))
records.append(save('chest-side',surface(chest,[(58,77),(70,70),(70,84),(58,92)])))
records.append(save('chest-top',surface(chest,[(34,64),(54,74),(69,66),(49,57)])))
records.append(save('barrel-wood',surface(barrel,[(38,58),(52,58),(52,82),(38,82)])))
if '--active-only' in sys.argv:
 sys.exit(0)
# Recover a complete native tree source piece, not pixels from the review sheet.
a=mpyq.MPQArchive(sys.argv[1],listfile=False)
h=(R/'campaign/town_assets.h').read_text();rows=re.search(r'townScenery\[.*?=\{(.*?)\};',h,re.S)[1]
x,z,frame=next(tuple(map(int,m)) for m in re.findall(r'\{(\d+),(\d+),(\d+)\}',rows) if int(m[2])==38)
grid=json.loads((R/'build/town-source-grid.json').read_text());n=grid[87-z][x+8]
cel=read_mpq(a,r'levels\towndata\town.cel');mi=read_mpq(a,r'levels\towndata\town.min');pal=read_mpq(a,r'levels\towndata\town.pal')
im=Image.new('P',(64,256));im.putpalette(pal)
for j,w in enumerate(struct.unpack_from('<16H',mi,(n-1)*32)):
 tile=tile_frame(cel,w);im.paste(tile,((j&1)*32,(j//2)*32),tile.point(lambda v:255 if v else 0,'1'))
rgba=im.convert('RGBA');rgba.putalpha(im.point(lambda v:255 if v else 0,'L'));rgba.crop((0,0,64,224)).save(P/'native-tree-reference.png')
box=rgba.crop((0,0,64,224)).getbbox();tree=rgba.crop(box)
# One upper branch cluster reused for the sparse autumn foliage cards.
leaf=tree.crop((0,0,min(tree.width,32),min(tree.height,32))).resize((32,32),Image.Resampling.NEAREST)
records.append(save('foliage',leaf))
# Native rocky/cliff microtile, not brick masonry.
x,z,frame=next(tuple(map(int,m)) for m in re.findall(r'\{(\d+),(\d+),(\d+)\}',rows) if int(m[2])==145)
n=grid[87-z][x+8];rock=Image.new('P',(64,256));rock.putpalette(pal)
for j,w in enumerate(struct.unpack_from('<16H',mi,(n-1)*32)):
 tile=tile_frame(cel,w);rock.paste(tile,((j&1)*32,(j//2)*32),tile.point(lambda v:255 if v else 0,'1'))
box=rock.crop((0,0,64,224)).getbbox();rock=rock.crop(box).convert('RGB');rock.save(P/'native-rock-reference.png')
# Select the centre of the rock surface and keep it neutral gray.
cx,cy=rock.width//2,rock.height//2
stone=rock.crop((max(0,cx-12),max(0,cy-12),min(rock.width,cx+12),min(rock.height,cy+12))).resize((32,32),Image.Resampling.NEAREST)
g=np.asarray(stone).mean(2);gray=np.stack([g,g,g],2).astype(np.uint8)
records.append(save('stone',Image.fromarray(gray)))
for name,arr in [('native-chest',chest),('native-barrel',barrel)]:
 Image.fromarray(np.dstack([original[arr.clip(0)],np.where(arr>0,255,0).astype(np.uint8)])).save(P/f'{name}-reference.png')
meta=dict(status='REVIEW ONLY - no ROM integration',palette_colors=8,palette_bytes=16,tiles=records,total_uncompressed_bytes=16+sum(x['texture_bytes']+x['mask_bytes'] for x in records),source='Original Diablo CEL/MIN surfaces; procedural low-poly geometry; not Meshy-generated',source_sha256={n:hashlib.sha256((P/n).read_bytes()).hexdigest() for n in ['Chest3.CEL','Barrel.CEL']})
(P/'textures.json').write_text(json.dumps(meta,indent=2)+'\n');print(json.dumps(meta,indent=2))
