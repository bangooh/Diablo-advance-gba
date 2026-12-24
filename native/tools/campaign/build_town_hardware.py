"""Five land patterns, distinct river/bridge patterns and prebaked distance fog."""
try:
 import numpy as np
except ImportError:
 np=None

def build(blob,add,ground,pieces,floorrecords,colors,townshades,original):
 # The three rocky bends also contain water in their bottom diamonds.
 # These are scenery pieces, but their floor must not become a land medoid.
 water_ids=set(range(262,278))|{279}|set(range(282,290))|{292,294,295,296,297,301,302,303,306,307,308,309,310,311,331,332,333,334,338,339,340,341,347,350,351,353,362,363,364,365,1160,1161,1162,1163,1164,1165};bridge_ids={312,313}
 # Preserve Pepin's source walkable floor footprint, including warm light
 # outside the doorway; medoids can relocate/repeat that baked illumination.
 pepin_floor={493,494,495,497,498,499,500,501,502,503,504,505,506,507,508,510,511,512,515,516,520,527,528,530,534,536,542,543,544,545,546,547,548,549,550}
 shoreline_ids={298,299,300,304,305}|pepin_floor
 # Tree base diamonds belong to the floor, never a camera-facing billboard.
 # Preserve their exact source samples, including roots and ground shadows.
 from build_native_props import TREE_ROOT_PIECES
 # Only trunk-bearing diamonds need distinct roots. Ground-only companions
 # use the same terrain palette/pattern policy as adjacent land, keeping the
 # visible pattern set within the 63-slot affine cache.
 shoreline_ids |= TREE_ROOT_PIECES
 if np is None or '--defer-rocks' in __import__('sys').argv:
  from build_town_hardware_plain import build_plain
  return build_plain(blob,add,ground,pieces,floorrecords,colors,townshades,original,water_ids,bridge_ids,shoreline_ids)
 ids=sorted(set(ground)-water_ids-bridge_ids-{0});weights=np.array([ground.count(n) for n in ids],dtype=np.float32)
 valid=[i for i,n in enumerate(ids) if len(set(blob[floorrecords[pieces[n]]:floorrecords[pieces[n]]+1024]))>2];weights=weights[valid];ids=[ids[i] for i in valid]
 pixels=np.array([list(blob[floorrecords[pieces[n]]:floorrecords[pieces[n]]+1024]) for n in ids],dtype=np.uint8)
 rgb=np.array(colors,dtype=np.float32)[pixels].reshape(len(ids),32,32,3);features=rgb.reshape(len(ids),8,4,8,4,3).mean(axis=(2,4)).reshape(len(ids),-1);chosen=[int(weights.argmax())]
 for _ in range(4):
  d=np.min(((features[:,None,:]-features[chosen][None,:,:])**2).mean(axis=2),axis=1);chosen.append(int((d*np.sqrt(weights)).argmax()))
 for _ in range(12):
  labels=((features[:,None,:]-features[chosen][None,:,:])**2).mean(axis=2).argmin(axis=1);next_chosen=[]
  for k in range(5):
   members=np.flatnonzero(labels==k)
   if not len(members):next_chosen.append(chosen[k]);continue
   center=np.average(features[members],axis=0,weights=weights[members]);next_chosen.append(int(members[((features[members]-center)**2).mean(axis=1).argmin()]))
  if next_chosen==chosen:break
  chosen=next_chosen
 labels=((features[:,None,:]-features[chosen][None,:,:])**2).mean(axis=2).argmin(axis=1);mapping={n:int(labels[i]) for i,n in enumerate(ids)}
 representatives=[bytes(pixels[i]) for i in chosen];rgbpal=np.array(colors,dtype=np.int32)
 # Native water/bank diamonds remain distinct: no fabricated water colours,
 # and no solid-ground tiles (278/280/281/290/291/293) misclassified as water.
 special=sorted((water_ids|bridge_ids|shoreline_ids)&set(original));special_map={n:5+i for i,n in enumerate(special)}
 representatives += [bytes(blob[floorrecords[pieces[n]]:floorrecords[pieces[n]]+1024]) for n in special]
 variants=list(representatives);near=list(range(len(variants)));far=near.copy()
 for i in range(5):far[i]=len(variants);variants.append(representatives[i].translate(bytes(townshades[2])))
 dark=len(variants);variants.append(representatives[0].translate(bytes(townshades[5])))
 target=np.array([72,72,80]);fog_table=[]
 for strength in (1,2,3,4):
  desired=(rgbpal*(4-strength)+target*strength)//4;fog=((desired[:,None,:]-rgbpal[None,1:143,:])**2).sum(2).argmin(1)+1
  fog_ids=[]
  for data in [representatives[0],bytes(blob[floorrecords[pieces[286]]:floorrecords[pieces[286]]+1024])]:
   fog_ids.append(len(variants));variants.append(bytes(fog[list(data)].astype(np.uint8)))
  fog_table.append([fog_ids[1 if i>=5 and special[i-5] in water_ids else 0] for i in range(len(representatives))])
 gray=int(((rgbpal[1:143]-target)**2).sum(1).argmin())+1;solid=len(variants);variants.append(bytes([gray])*1024)
 # ROM variant IDs are separate from the 63 resident VRAM slots.
 assert len(variants)<255,len(variants)
 off=add(b''.join(variants));watermask=[int(n in water_ids) for n in original];patterns=[special_map[n] if n in special_map else mapping.get(g,0) for n,g in zip(original,ground)];bridges=[(i%80,79-i//80) for i,n in enumerate(original) if n in bridge_ids]
 header=[f'#define TOWN_FLOOR_VARIANTS {len(variants)}',f'#define TOWN_DARK_PATTERN {dark}',f'#define TOWN_FOG_PATTERN {solid}','static const unsigned townHardwareFloorOffset='+str(off)+';','static const u8 townGroundPatterns[6400]={'+','.join(map(str,patterns))+'};','static const u8 townWaterCells[6400]={'+','.join(map(str,watermask))+'};','static const u8 townBridgeCells[][2]={'+','.join('{%d,%d}'%p for p in bridges)+'};','static const u8 townFarVariants[]={'+','.join(map(str,far))+'};','static const u8 townFogVariants[4]['+str(len(representatives))+']={'+','.join('{'+','.join(map(str,row))+'}' for row in fog_table)+'};']
 return header,dict(representatives=[ids[i] for i in chosen]+special,bytes=len(variants)*1024,variants=len(variants),water_cells=sum(watermask),bridge_cells=len(bridges),fog_start_tiles=8,fog_full_tiles=12,fog_steps=4,runtime_floor_resolution=[16,16],town_map_world_span=32,water_style='original town CEL/MIN water and shoreline diamonds; palette remapping only')
