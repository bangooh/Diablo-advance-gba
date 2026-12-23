"""Build shoulder-view town inputs from the port's native sector/MIN/SOL rules.
Frontend compositing follows pack_front_screens.py; town grid pack_town.py.
"""
from pathlib import Path
import sys,re,struct,json,io,zlib,ctypes,subprocess,hashlib
from PIL import Image
R=Path(__file__).resolve().parents[2];sys.path[:0]=[str(R),str(R/'tools'),str(R/'tools/vendor/mpyq')]
import mpyq
from extract_assets import read_mpq,tile_frame
arc=mpyq.MPQArchive(sys.argv[1],listfile=False);sources={}
def read(n):
 b=read_mpq(arc,n);sources[n]=hashlib.sha256(b).hexdigest();return b
subprocess.run(['cc','-shared','-fPIC','-O3',str(R/'tools/campaign/lz77.c'),'-o',str(R/'build/lz77.so')],check=True)
f=ctypes.CDLL(str(R/'build/lz77.so')).campaign_lz77;f.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p]
def fast(raw):
 out=ctypes.create_string_buffer(len(raw)*2+32);n=f(raw,len(raw),out);return out.raw[:n]
def arr(h,n):return list(map(int,re.findall(r'\d+',re.search(n+r'\[.*?\]\s*=\s*\{([^}]+)',h,re.S)[1])))
worldpal=arr((R/'assets.h').read_text(),'palette');uipal=arr((R/'system_art.h').read_text(),'systemPalette')
def rgb(p):return [tuple(((v>>s)&31)*255//31 for s in (0,5,10)) for v in p]
def quant(im,p):
 q=Image.new('P',(1,1));colors=rgb(p);q.putpalette([v for c in colors for v in c]+[0]*(768-3*len(p)));return im.convert('RGB').quantize(palette=q,dither=Image.Dither.NONE)
header=['/* Source-derived town grid and shoulder-view image bank. */'];blob=bytearray()
def add(b):
 while len(blob)%4:blob.append(0)
 off=len(blob);blob.extend(b);return off
# The exact native frontend is appended by build_native_frontend.extend.
# Reserve only its header here; avoid keeping obsolete resampled screens.
header+=['static const unsigned townFront[][2]={};']
files={n:read('levels\\towndata\\'+n) for n in ['town.cel','town.min','town.til','town.sol','town.pal','sector1s.dun','sector2s.dun','sector3s.dun','sector4s.dun']}
grid=[[0]*96 for _ in range(96)]
for sec,ox,oy,w,h in [(1,46,46,25,25),(2,46,0,25,23),(3,0,46,23,25),(4,0,0,23,23)]:
 data=files[f'sector{sec}s.dun'];assert struct.unpack_from('<HH',data)==(w,h)
 for y in range(h):
  for x in range(w):
   n=struct.unpack_from('<H',data,4+(y*w+x)*2)[0];vals=[v+1 for v in struct.unpack_from('<4H',files['town.til'],(n-1)*8)] if n else [0]*4
   for k,v in enumerate(vals):grid[oy+2*y+(k>>1)][ox+2*x+(k&1)]=v
pal=files['town.pal'];colors=rgb(worldpal[:168]);lut=bytes([min(range(1,168),key=lambda j:sum((colors[j][k]-pal[i*3+k])**2 for k in range(3))) for i in range(256)])
used=sorted({grid[y][x] for y in range(8,88) for x in range(8,88)});pieces={};heights=[];floorrecords=[];facerecords=[];floorcache={};facecache={}
images={}
for n in used:
 im=Image.new('P',(64,256),0)
 if n:
  for j,w in enumerate(struct.unpack_from('<16H',files['town.min'],(n-1)*32)):
   tile=tile_frame(files['town.cel'],w);im.paste(tile,((j&1)*32,(j//2)*32),tile.point(lambda v:255 if v else 0,'1'))
 images[n]=im
# Town has outdoor colours; remap player pixels into this palette at draw time.
original_colors=colors
native=Image.frombytes('P',(256,1),bytes(range(256)));native.putpalette(pal)
from build_lower_facades import palette as lower_palette, build as build_lower
qp=native.convert('RGB').quantize(colors=142,dither=Image.Dither.NONE).getpalette()
townpal=[0]+[sum((qp[i*3+k]>>3)<<shift for k,shift in enumerate((0,5,10))) for i in range(142)]+lower_palette(R)+[0]
colors=rgb(townpal)
def nearest(c):return min(range(1,168),key=lambda j:sum((colors[j][k]-c[k])**2 for k in range(3)))
lut=bytes(nearest(pal[i*3:i*3+3]) if i else 167 for i in range(256))
player_lut=[nearest(c) for c in original_colors]+list(range(168,256))
townshades=[]
for level in range(16):
 row=[nearest(tuple(v*(15-level)//15 for v in c)) for c in colors]+list(range(168,256));row[0]=row[167]=167;townshades.append(row)
header+=['static const u16 townPalette[168]={'+','.join(map(str,townpal))+'};','static const u8 townPlayerLut[256]={'+','.join(map(str,player_lut))+'};','static const u8 townShades[16][256]={'+','.join('{'+','.join(map(str,row))+'}' for row in townshades)+'};']
# Frequency-weighted shared wall palette: at most 16 world-palette entries.
samples=bytes(c for im in images.values() for c in im.crop((0,0,64,224)).tobytes() if c)
sample=Image.frombytes('P',(len(samples),1),samples);sample.putpalette(pal)
q=sample.convert('RGB').quantize(colors=12,method=Image.Quantize.MEDIANCUT,dither=Image.Dither.NONE)
qp=q.getpalette();wall_palette=[167]
for i in range(len(q.getcolors())):
 c=qp[3*i:3*i+3];v=min(range(1,168),key=lambda j:sum((colors[j][k]-c[k])**2 for k in range(3)))
 if v not in wall_palette:wall_palette.append(v)
wall_lut=bytes(0 if i==0 else min(range(len(wall_palette)),key=lambda j:sum((colors[wall_palette[j]][k]-pal[3*i+k])**2 for k in range(3))) for i in range(256))
header+=['static const u8 townWallPalette[]={'+','.join(map(str,wall_palette))+'};']
original_faces=set();original_face_bytes=0
# drawWalls returns through drawTownGeometry before reaching the legacy
# per-SOL-cell town wall renderer. Retain its table shape for tooling, but
# omit 177 KiB of unreachable textures to fit restored native wall artwork.
legacy_blank=bytes(1280);legacy_packed=fast(legacy_blank)
facecache[legacy_blank]=(add(legacy_packed),len(legacy_packed))
for n in used:
 im=images[n]
 # Source diamond edge transparency must not become a black square seam.
 samples=bytearray(im.getpixel((32+u-v,224+(u+v)//2)) for v in range(32) for u in range(32))
 if any(samples) and 0 in samples:
  queue=[i for i,c in enumerate(samples) if c]
  for at in queue:
   for dx,dy in ((1,0),(-1,0),(0,1),(0,-1)):
    x,y=at%32+dx,at//32+dy
    if 0<=x<32 and 0<=y<32 and not samples[y*32+x]:samples[y*32+x]=samples[at];queue.append(y*32+x)
 floor=bytes(samples).translate(lut)
 if floor not in floorcache:floorcache[floor]=add(floor)
 faces=[]
 # Two native vertical slices, resampled vertically into the existing wall
 # renderer's32x80 texture format. Preserve source footprint and SOL collision.
 for side in range(2):
  source=bytes(im.getpixel((u if not side else 32+u, min(255,(62-u//2 if not side else 47+u//2)+v*2))) for v in range(80) for u in range(32))
  original=source.translate(lut)
  if original not in original_faces:original_faces.add(original);original_face_bytes+=len(fast(original))
  indexed=source.translate(wall_lut)
  raw=bytes(indexed[i]|indexed[i+1]<<4 for i in range(0,2560,2))
  faces.append(facecache[legacy_blank])
 box=im.getbbox();heights.append(0 if not box or box[1]>=208 else min(1000,(224-box[1])*4))
 pieces[n]=len(floorrecords);floorrecords.append(floorcache[floor]);facerecords.append(faces)
solid=lambda n:n==0 or (files['town.sol'][n-1]&1)
cells=bytes(int(n and not solid(n) and 10<=x<84 and 10<=y<84) for y in range(8,88) for x in range(8,88) for n in [grid[y][x]])
header+=['static const u16 townHeights[]={'+','.join(map(str,heights))+'};','static const u8 townCells[6400]={'+','.join(map(str,cells))+'};','static const u16 townPieces[6400]={'+','.join(str(pieces[grid[y][x]]) for y in range(8,88) for x in range(8,88))+'};','static const unsigned townFloorOffsets[]={'+','.join(map(str,floorrecords))+'};','static const unsigned townFaces[][2][2]={'+','.join('{{%d,%d},{%d,%d}}'%(p[0]+p[1]) for p in facerecords)+'};']
from build_town_geometry import build as build_geometry
geometry,ground=build_geometry(R,images,grid,files,lut,wall_palette,wall_lut,add,fast)
header+=geometry
header+=['static const u16 townGroundPieces[6400]={'+','.join(str(pieces[n]) for n in ground)+'};']
from build_town_hardware import build as build_hardware
hardware,hardware_report=build_hardware(blob,add,ground,pieces,floorrecords,colors,townshades,[grid[y][x] for y in range(8,88) for x in range(8,88)])
header+=hardware
(R/'campaign/town-hardware.json').write_text(json.dumps(hardware_report,indent=2)+'\n')
# Same fixed NPC coordinates/art as the port (crop origin8,8).
specs=[('GRISWOLD',62,63,r'Towners\Smith\SmithN.CEL'),('OGDEN',55,62,r'Towners\TwnF\TwnFN.CEL'),('WOUNDED TOWNSMAN',24,32,r'Towners\Butch\Deadguy.CEL'),('ADRIA',80,20,r'Towners\TownWmn1\Witch.CEL'),('GILLIAN',43,66,r'Towners\TownWmn1\WmnN.CEL'),('WIRT',11,53,r'Towners\TownBoy\PegKid1.CEL'),('PEPIN',55,79,r'Towners\Healer\Healer.CEL'),('CAIN',62,71,r'Towners\Strytell\Strytell.CEL'),('FARNHAM',71,84,r'Towners\Drunk\TwnDrunk.CEL')]
npcframes=[];npcs=[]
for name,x,y,path in specs:
 data=read(path);n=struct.unpack_from('<I',data)[0];offs=struct.unpack_from('<'+'I'*(n+1),data,4);first=len(npcframes)
 for start,end in zip(offs,offs[1:]):
  raw=data[start:end];at=struct.unpack_from('<H',raw)[0];px=[]
  while at<len(raw):
   v=raw[at];at+=1
   if v>=128:px.extend([0]*(256-v))
   else:px.extend(raw[at:at+v]);at+=v
  assert len(px)%96==0
  im=Image.frombytes('P',(96,len(px)//96),bytes(px)).transpose(Image.Transpose.FLIP_TOP_BOTTOM);box=im.getbbox() or (0,0,1,1);crop=im.crop(box);pixels=bytes(255 if c==0 else lut[c] for c in crop.tobytes());packed=fast(pixels)
  npcframes.append((add(packed),len(packed),crop.width,crop.height,48-box[0],im.height-box[1]))
 npcs.append((name,x-8,y-8,first,n))
# Original three cows (Towners InitCows); eight camera-relative CEL views.
cowdata=read(r'Towners\Animals\Cow.CEL');cowoffs=list(struct.unpack_from('<8I',cowdata))+[len(cowdata)]
cowfirst=len(npcframes)
for direction in range(8):
 data=cowdata[cowoffs[direction]:cowoffs[direction+1]];n=struct.unpack_from('<I',data)[0];assert n==12
 offs=struct.unpack_from('<13I',data,4);first=len(npcframes)
 for start,end in zip(offs,offs[1:]):
  raw=data[start:end];at=struct.unpack_from('<H',raw)[0];px=[]
  while at<len(raw):
   v=raw[at];at+=1
   if v>=128:px.extend([0]*(256-v))
   else:px.extend(raw[at:at+v]);at+=v
  assert len(px)%128==0
  im=Image.frombytes('P',(128,len(px)//128),bytes(px)).transpose(Image.Transpose.FLIP_TOP_BOTTOM);box=im.getbbox()or(0,0,1,1);crop=im.crop(box)
  pixels=bytes(255 if c==0 else lut[c]for c in crop.tobytes());packed=fast(pixels)
  npcframes.append((add(packed),len(packed),crop.width,crop.height,64-box[0],im.height-box[1]))
 pad=min(f[5]-f[3]for f in npcframes[first:first+12])
 npcframes[first:first+12]=[(*f[:5],f[5]-pad)for f in npcframes[first:first+12]]
for x,y,d in [(58,16,1),(56,14,3),(59,20,4)]:npcs.append(('COW',x-8,y-8,cowfirst+d*12,12))
header += [f'#define TOWN_COW_FIRST {cowfirst}', 'static const u8 townCowDirections[3]={1,3,4};']
header+=['static const unsigned townNpcFrames[][6]={'+','.join('{'+','.join(map(str,p))+'}' for p in npcframes)+'};','static const u16 townNpcs[][4]={'+','.join('{%d,%d,%d,%d}'%p[1:] for p in npcs)+'};','static const char*const townNpcNames[]={'+','.join(json.dumps(p[0]) for p in npcs)+'};','extern const u8 townBank[];']
header+=[build_lower(R,add,fast,townpal)]
from town_coordinates import convert
world_header,blob=convert('\n'.join(header)+'\n',blob)
from build_native_frontend import extend,ground_npcs,prepare
prepare(sys.argv[1])
world_header,blob=extend(ground_npcs(world_header),blob)
(R/'campaign/town_assets.h').write_text(world_header);(R/'campaign/town-bank.bin').write_bytes(blob);(R/'campaign/town_bank.s').write_text('.section .rodata\n.balign 4\n.global townBank\ntownBank:\n.incbin "campaign/town-bank.bin"\n')
(R/'campaign/town-assets.json').write_text(json.dumps(dict(bytes=len(blob),pieces=len(used),npc_frames=len(npcframes),source_hashes=sources,collision_cells=sum(cells),crop=[8,8,80,80],floor_bytes=1024*len(floorcache),frontend_frames=30,wall_palette=wall_palette,wall_colors=len(wall_palette),wall_faces=len(facerecords)*2,wall_unique_faces=len(facecache),wall_packed_bytes=sum(n for _,n in facecache.values()),wall_original_unique_faces=len(original_faces),wall_original_packed_bytes=original_face_bytes,wall_codec="LZ77 of 4-bit indices"),indent=2)+'\n');print('town bank',len(blob),'pieces',len(used),'NPC frames',len(npcframes))
