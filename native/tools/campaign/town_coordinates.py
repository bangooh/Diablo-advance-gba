"""Convert the native downward-Y town to the renderer's upward-Z world.
Cells reflect around 79; geometry boundaries reflect around 80. No sprite
pixels or UI are mirrored. This transform is its own inverse.
"""
import re
SIZE=80

def convert(header, bank):
 def change(name,width,transform):
  nonlocal header
  pattern=r'(\b'+name+r'\[[^;]+?=\{)(.*?)(\};)'
  match=re.search(pattern,header,re.S);assert match,name
  values=list(map(int,re.findall(r'-?\d+',match[2])));assert len(values)%width==0
  rows=[values[i:i+width] for i in range(0,len(values),width)]
  result=transform(rows)
  body=','.join(map(str,result[0])) if width==6400 else ','.join('{'+','.join(map(str,row))+'}' for row in result)
  header=header[:match.start(2)]+body+header[match.end(2):]
 def grid(rows):
  a=rows[0];return [[v for z in reversed(range(SIZE)) for v in a[z*SIZE:(z+1)*SIZE]]]
 for name in ['townCells','townPieces','townGroundPieces','townBuildingIds','townGroundPatterns','townWaterCells']:change(name,6400,grid)
 def points(rows):
  for r in rows:r[1]=SIZE-1-r[1]
  return rows
 change('townNpcs',4,points);change('townScenery',3,points)
 def rects(rows):
  for r in rows:r[1],r[3]=SIZE-r[3],SIZE-r[1]
  return rows
 change('townBuildings',7,rects);change('townBoxBuildings',5,rects)
 def doors(rows):
  for r in rows:r[1]=SIZE-1-r[1];r[2]=r[2]^1 if r[2]>=2 else r[2]
  return rows
 change('townFacadeDoors',3,doors)
 def segments(rows):
  for r in rows:r[3]=SIZE*256-r[3];r[5]=SIZE*256-r[5];r[1]=r[1]^1 if r[1]>=2 else r[1]
  return rows
 change('townWallSegments',7,segments)
 def faces(rows):
  for r in rows:
   for k in range(4):r[3+k*3]=SIZE*256-r[3+k*3]
  return rows
 if 'cathedralFaces[' in header:change('cathedralFaces',22,faces)
 # Keep floor texels attached to the same source tiles after reflecting Z.
 offsets=set(map(int,re.findall(r'\d+',re.search(r'townFloorOffsets\[.*?=\{([^}]+)',header,re.S)[1])))
 hardware=int(re.search(r'townHardwareFloorOffset=(\d+)',header)[1])
 offsets.update(hardware+i*1024 for i in range(int(re.search(r'#define TOWN_FLOOR_VARIANTS (\d+)',header)[1])))
 for offset in offsets:
  raw=bytes(bank[offset:offset+1024]);assert len(raw)==1024
  bank[offset:offset+1024]=b''.join(raw[y*32:(y+1)*32] for y in reversed(range(32)))
 # Prepack the exact existing 16x16 hardware sampling, after reflecting Z.
 # Each resident pattern can then be uploaded with 64 aligned word copies.
 while len(bank)%4:bank.append(0)
 packed_offset=len(bank)
 count=int(re.search(r'#define TOWN_FLOOR_VARIANTS (\d+)',header)[1])
 for variant in range(count):
  base=hardware+variant*1024
  bank.extend(bank[base+((tile//2)*16+row*2)*32+(tile%2)*16+x*2]
              for tile in range(4) for row in range(8) for x in range(8))
 header+='\nstatic const unsigned townHardwareTilesOffset='+str(packed_offset)+';\n'
 return header,bank
