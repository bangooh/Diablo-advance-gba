"""Validate all town bank streams with an independent LZ decoder and runtime C."""
from pathlib import Path
import ctypes,json,re,subprocess,struct
R=Path(__file__).resolve().parents[2];h=(R/'campaign/town_assets.h').read_text();bank=(R/'campaign/town-bank.bin').read_bytes()
def values(name):
 body=re.search(r'\b'+name+r'\[[^;]+?=\{(.*?)\};',h,re.S)[1]
 return list(map(int,re.findall(r'-?\d+',body)))
def decode(s):
 assert s[0]==16;length=int.from_bytes(s[1:4],'little');out=bytearray();p=4
 while len(out)<length:
  flags=s[p];p+=1
  for bit in (128,64,32,16,8,4,2,1):
   if len(out)==length:break
   if flags&bit:
    a,b=s[p:p+2];p+=2;distance=((a&15)<<8|b)+1
    for _ in range((a>>4)+3):out.append(out[-distance])
   else:out.append(s[p]);p+=1
 assert len(out)==length
 return bytes(out)
subprocess.run(['cc','-O2','-shared','-fPIC',str(R/'campaign/fast_decode.c'),'-o',str(R/'build/town-decoder.so')],check=True)
f=ctypes.CDLL(str(R/'build/town-decoder.so')).campaignFastDecode;f.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p,ctypes.c_uint]
palette=values('townWallPalette');assert len(palette)<=16
seen=set();shared=0
for name,stride in [('townFront',2),('townFaces',2),('townNpcFrames',6),('townMaterials',2),('townSceneryFrames',6),('townNativePropFrames',8)]:
 v=values(name)
 for i in range(0,len(v),stride):
  off,n=v[i:i+2];assert off%4==0 and off+n<=len(bank)
  if name=='townNativePropFrames':
   w,height=v[i+2:i+4];assert n==height*8
   for y in range(height):
    raw,first,end=struct.unpack_from('<IHH',bank,off+y*8)
    assert 0<=first<=end<=w and raw+end-first<=len(bank)
   continue
  s=bank[off:off+n];expected=decode(s)
  size=38400 if name=='townFront' else 1280 if name in ('townFaces','townMaterials') else v[i+2]*v[i+3]
  assert len(expected)==size and size<=38400
  out=ctypes.create_string_buffer(size);assert f(out,size,s,n)==0 and out.raw==expected
  if name in ('townFaces','townMaterials'):
   assert max(max(c&15,c>>4) for c in expected)<len(palette)
   if off in seen:shared+=1
   seen.add(off)
cells=values('townCells');pieces=values('townPieces');floor=values('townFloorOffsets');assert len(cells)==len(pieces)==6400
for off in floor:assert off+1024<=len(bank)
assert max(pieces)<len(floor)
# Source spawn and cathedral landing share a connected walkable component.
seen_cells={19*80+67};queue=list(seen_cells)
for at in queue:
 for dx,dz in ((1,0),(-1,0),(0,1),(0,-1)):
  x,z=at%80+dx,at//80+dz;n=z*80+x
  if 0<=x<80 and 0<=z<80 and cells[n] and n not in seen_cells:seen_cells.add(n);queue.append(n)
assert 58*80+17 in seen_cells
print(f'PASS 30 frontend, {len(values("townNpcFrames"))//6} NPC, {len(seen)} shared wall streams; {len(palette)} colours; {shared} reused faces; source spawn/entry connected')

buildings=values('townBuildings');ids=values('townBuildingIds');ground=values('townGroundPieces');assert len(ids)==len(ground)==6400 and max(ground)<len(floor)
for i in range(0,len(buildings),7):
 x,z,xx,zz,axis,eave,rise=buildings[i:i+7];assert 0<=x<xx<=80 and 0<=z<zz<=80 and axis in (0,1) and 0<eave<1500 and 0<rise<1500
 for yy in range(z,zz):
  for xxx in range(x,xx):assert ids[yy*80+xxx]==i//7+1
assert len(values('townPalette'))==168 and len(values('townPlayerLut'))==256 and len(values('townShades'))==4096
print('PASS building bounds, shared facade/roof streams, alpha scenery, outdoor palette, player remap and ground references')

# The legacy slices must not consume ROM after the native-prop replacement.
assert not values('townScenery') and not values('townSceneryFrames')
print('PASS obsolete scenery streams omitted')
