"""Native regional wall faces and floor sampling; no sprite/texture downscaling."""
from pathlib import Path
from collections import Counter
import sys,re,struct,json,hashlib,zlib
from PIL import Image
R=Path(__file__).resolve().parents[2];sys.path.insert(0,str(R))
from extract_assets import tile_frame
palette=list(map(int,re.search(r'palette\[.*?\]\s*=\s*\{([^}]+)',(R/'assets.h').read_text()).group(1).split(',')))
rgb=[((c&31)*255//31,((c>>5)&31)*255//31,((c>>10)&31)*255//31) for c in palette]
shade=list(map(int,re.findall(r'\d+',re.search(r'shades\[.*?=\s*\{(.*)\};',(R/'shades.h').read_text(),re.S)[1])))
assert len(shade)==4096
bank=bytearray();indices={};headers=['/* Native CEL/MIN regional textures; generated, no rescaling. */'];meta=[]
def face(im,side):
 off=im.height-160
 return bytes(im.getpixel((u,off+62-u//2+v)) if side==0 else im.getpixel((32+u,off+47+u//2+v)) for v in range(80) for u in range(32))
for region in (2,3,4):
 base=R/f'campaign-assets/Levels/L{region}Data';cel=(base/f'L{region}.CEL').read_bytes();mini=(base/f'L{region}.MIN').read_bytes();sol=(base/f'L{region}.SOL').read_bytes();pal=(base/f'L{region}_1.PAL').read_bytes();til=(base/f'L{region}.TIL').read_bytes()
 stride=len(mini)//len(sol);assert stride in (20,32)
 lut=bytes(min(range(168),key=lambda j:sum((rgb[j][k]-pal[i*3+k])**2 for k in range(3))) for i in range(256))
 images=[]
 for i in range(len(sol)):
  words=struct.unpack_from('<'+'H'*(stride//2),mini,i*stride);im=Image.new('P',(64,stride//4*32))
  for j,w in enumerate(words):
   tile=tile_frame(cel,w);im.paste(tile,((j&1)*32,j//2*32),tile.point(lambda c:255 if c else 0,'1'))
  images.append(im)
 faces=[(face(im,0),face(im,1)) for im in images]
 usage=Counter(struct.unpack('<'+'H'*(len(til)//2),til))
 fills=[]
 for side in range(2):
  source=max((i for i in range(len(sol)) if sol[i]&1),key=lambda i:(sum(c!=0 for c in faces[i][side]),usage[i]))
  fills.append(faces[source][side])
 table=[]
 for pair in faces:
  ids=[]
  for side,pixels in enumerate(pair):
   if not any(pixels):pixels=pair[1-side]
   pixels=bytes(lut[c or fills[side][j]] for j,c in enumerate(pixels))
   if pixels not in indices:indices[pixels]=len(bank)//2560;bank.extend(pixels)
   ids.append(indices[pixels])
  table.append(ids)
 headers.append(f'static const u16 campaignFaces{region}[{len(table)}][2]={{'+','.join('{%d,%d}'%tuple(p) for p in table)+'};')
 def floor_pixels(im):return bytes(im.getpixel((32+u-v,im.height-32+(u+v)//2)) for v in range(32) for u in range(32))
 floors=[floor_pixels(im) for im in images]
 chosen=max((i for i in range(len(sol)) if not sol[i]&1),key=lambda i:(sum(c!=0 for c in floors[i])==1024,usage[i],sum(c!=0 for c in floors[i])))
 pixels=bytes(lut[c] for c in floors[chosen]);lit=bytes((shade[l*256+c] or 167) for l in range(16) for c in pixels)
 headers.append(f'static const u8 campaignFloor{region}[16][1024]={{'+','.join('{'+','.join(map(str,lit[l*1024:(l+1)*1024]))+'}' for l in range(16))+'};')
 preview=Image.frombytes('P',(32,32),pixels);preview.putpalette([v for c in rgb for v in c]);preview.resize((256,256),Image.Resampling.NEAREST).save(R/f'build/campaign16/floor{region}.png')
 meta.append(dict(region=region,pieces=len(sol),mini_stride=stride,floor_piece=chosen,wall_fill_source='maximum covered native side, weighted by TIL frequency'))
raw=bytes(bank);bank=bytearray();offsets=[];sizes=[]
for off in range(0,len(raw),2560):
 packed=zlib.compress(raw[off:off+2560],9)[2:-4];assert zlib.decompress(packed,-15)==raw[off:off+2560]
 offsets.append(len(bank));sizes.append(len(packed));bank.extend(packed)
headers+=['extern const u8 campaignWallPixels[];','static const unsigned campaignWallOffsets[]={'+','.join(map(str,offsets))+'};','static const u16 campaignWallSizes[]={'+','.join(map(str,sizes))+'};']
(R/'campaign/region_art.h').write_text('\n'.join(headers)+'\n');(R/'campaign/region-walls.bin').write_bytes(bank)
(R/'campaign/region_bank.s').write_text('.section .rodata\n.balign 4\n.global campaignWallPixels\ncampaignWallPixels:\n.incbin "campaign/region-walls.bin"\n')
(R/'campaign/region-art-manifest.json').write_text(json.dumps(dict(regions=meta,unique_faces=len(indices),raw_bytes=len(raw),source_pixel_hash=hashlib.sha256(raw).hexdigest(),bytes=len(bank),sha256=hashlib.sha256(bank).hexdigest()),indent=2)+'\n')
print('Native region faces',len(indices),'bytes',len(bank),meta)
