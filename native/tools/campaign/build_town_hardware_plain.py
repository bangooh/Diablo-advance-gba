"""Dependency-free implementation of the town medoid/fog asset conversion."""
from collections import Counter
from math import sqrt

def build_plain(blob,add,ground,pieces,floorrecords,colors,townshades,original,water_ids,bridge_ids,shoreline_ids):
 def pixels(n):
  off=floorrecords[pieces[n]]
  return bytes(blob[off:off+1024])
 counts=Counter(ground)
 ids=[n for n in sorted(set(ground)-water_ids-bridge_ids-{0}) if len(set(pixels(n)))>2]
 weights=[counts[n] for n in ids];data=[pixels(n) for n in ids]
 features=[]
 for tile in data:
  row=[]
  for y in range(0,32,4):
   for x in range(0,32,4):
    for c in range(3):row.append(sum(colors[tile[(y+dy)*32+x+dx]][c] for dy in range(4) for dx in range(4))/16)
  features.append(row)
 def dist(a,b):return sum((x-y)**2 for x,y in zip(a,b))/len(a)
 chosen=[max(range(len(ids)),key=lambda i:weights[i])]
 for _ in range(4):
  chosen.append(max(range(len(ids)),key=lambda i:min(dist(features[i],features[j]) for j in chosen)*sqrt(weights[i])))
 def labels():return [min(range(5),key=lambda k:dist(f,features[chosen[k]])) for f in features]
 for _ in range(12):
  lab=labels();updated=[]
  for k in range(5):
   members=[i for i,v in enumerate(lab) if v==k]
   if not members:updated.append(chosen[k]);continue
   total=sum(weights[i] for i in members)
   centre=[sum(features[i][c]*weights[i] for i in members)/total for c in range(len(features[0]))]
   updated.append(min(members,key=lambda i:dist(features[i],centre)))
  if updated==chosen:break
  chosen=updated
 mapping=dict(zip(ids,labels()));special=sorted((water_ids|bridge_ids|shoreline_ids)&set(original))
 special_map={n:5+i for i,n in enumerate(special)}
 representatives=[data[i] for i in chosen]+[pixels(n) for n in special]
 variants=list(representatives);far=list(range(len(variants)))
 for i in range(5):far[i]=len(variants);variants.append(representatives[i].translate(bytes(townshades[2])))
 dark=len(variants);variants.append(representatives[0].translate(bytes(townshades[5])))
 target=(72,72,80);fog_table=[]
 def nearest(rgb):return min(range(1,143),key=lambda i:sum((rgb[k]-colors[i][k])**2 for k in range(3)))
 for strength in (1,2,3,4):
  fog=bytes(nearest(tuple((color[k]*(4-strength)+target[k]*strength)//4 for k in range(3))) for color in colors)
  # Colors has 168 entries, but all native floor entries are in that range.
  fog=fog+bytes(range(len(fog),256))
  fog_ids=[]
  for tile in [representatives[0],pixels(286)]:
   fog_ids.append(len(variants));variants.append(tile.translate(fog))
  fog_table.append([fog_ids[int(i>=5 and special[i-5] in water_ids)] for i in range(len(representatives))])
 solid=len(variants);variants.append(bytes([nearest(target)])*1024)
 assert len(variants)<255
 off=add(b''.join(variants));watermask=[int(n in water_ids) for n in original]
 patterns=[special_map[n] if n in special_map else mapping.get(g,0) for n,g in zip(original,ground)]
 bridges=[(i%80,79-i//80) for i,n in enumerate(original) if n in bridge_ids]
 def arr(name,values):return 'static const u8 '+name+'[]={'+','.join(map(str,values))+'};'
 header=[f'#define TOWN_FLOOR_VARIANTS {len(variants)}',f'#define TOWN_DARK_PATTERN {dark}',f'#define TOWN_FOG_PATTERN {solid}',f'static const unsigned townHardwareFloorOffset={off};',
         arr('townGroundPatterns',patterns),arr('townWaterCells',watermask),arr('townFarVariants',far),
         'static const u8 townBridgeCells[][2]={'+','.join('{%d,%d}'%p for p in bridges)+'};',
         f'static const u8 townFogVariants[4][{len(representatives)}]={{'+','.join('{'+','.join(map(str,row))+'}' for row in fog_table)+'};']
 return header,dict(representatives=[ids[i] for i in chosen]+special,bytes=len(variants)*1024,variants=len(variants),water_cells=sum(watermask),bridge_cells=len(bridges),fog_start_tiles=8,fog_full_tiles=12,fog_steps=4,runtime_floor_resolution=[16,16],town_map_world_span=32,water_style='original town CEL/MIN water and shoreline diamonds; palette remapping only',builder='python scalar fallback')
