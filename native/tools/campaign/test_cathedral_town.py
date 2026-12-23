"""Audit cathedral bank geometry and NPC coordinates against both source ports."""
from pathlib import Path
import re,runpy,ast,json
R=Path(__file__).resolve().parents[2];v=runpy.run_path(str(R/'tools/campaign/test_town_assets.py'));values=v['values'];bank=v['bank']
pal=values('cathedralPalette');assert len(pal)<=16
materials=values('cathedralMaterials')
for i in range(0,len(materials),2):
 off,n=materials[i:i+2];assert off+n<=len(bank);raw=v['decode'](bank[off:off+n]);assert len(raw)==1280;assert all((b&15)<len(pal) and (b>>4)<len(pal) for b in raw)
faces=values('cathedralFaces');assert len(faces)%22==0
for i in range(0,len(faces),22):
 f=faces[i:i+22];assert f[0]<=3
 for k in range(4):assert 0<=f[1+3*k]<80*256 and 0<=f[3+3*k]<80*256 and 0<=f[2+3*k]<=2500
ref=R.parent/'diablo-gba-reference/game-source'
module=ast.parse((ref/'tools/pack_towners.py').read_text())
specs=next(ast.literal_eval(n.value) for n in module.body if isinstance(n,ast.Assign) and any(isinstance(t,ast.Name) and t.id=='specs' for t in n.targets))
original=(ref/'source_assets/item_catalog/towners.cpp').read_text()
sourcecoords=[tuple(map(int,p)) for p in re.findall(r'InitTownerInfo\(numtowners, 96, TRUE, TOWN_\w+, (\d+), (\d+),',original)][:9]
npcs=values('townNpcs');assert len(npcs)==36
cells=values('townCells');ids=values('townBuildingIds');scenery=values('townScenery')
trees=set(map(int,re.findall(r'case (\d+):',(R/'campaign/town_layout.inc').read_text())))
originalcells=cells[:]
for at,bid in enumerate(ids):
 if bid:cells[at]=1
for i in range(0,len(scenery),3):
 x,z,frame=scenery[i:i+3]
 if 0<x<79 and 0<z<79 and frame not in trees and not(x<24 and z>=56):cells[z*80+x]=1
for i in range(0,len(scenery),3):
 x,z,frame=scenery[i:i+3]
 if frame in trees:cells[z*80+x]=originalcells[z*80+x]
for z in range(56,80):
 for x in range(24):cells[z*80+x]=originalcells[z*80+x]
for z in range(16,18):
 for x in range(52,54):cells[z*80+x]=0
boxes=values('townBoxBuildings');assert len(boxes)==45
for i in range(0,len(boxes),5):
 ax,az,bx,bz,height=boxes[i:i+5];assert ax<bx and az<bz
 for z in range(az,bz):
  for x in range(ax,bx):assert originalcells[z*80+x]==0;cells[z*80+x]=0
visited={19*80+67};queue=list(visited)
for at in queue:
 x,z=at%80,at//80
 for dx,dz in [(1,0),(-1,0),(0,1),(0,-1)]:
  xx,zz=x+dx,z+dz;to=zz*80+xx
  if 0<=xx<80 and 0<=zz<80 and cells[to] and to not in visited:visited.add(to);queue.append(to)
rows=[]
for i,(name,x,z,_) in enumerate(specs):
 assert (x,z)==sourcecoords[i]==(npcs[i*4]+8,79-npcs[i*4+1]+8)
 a,b=x-8,79-(z-8);approaches=[at for at in visited if 0<(at%80-a)**2+(at//80-b)**2<=2];assert approaches,(name,'unreachable')
 rows.append(dict(name=name,source=[x,z],quarter=[a,b],reachable_approach_tiles=len(approaches)))
assert 58*80+17 in visited
print('PASS cathedral materials and face bounds; nine NPC source/port coordinates and reachable approach tiles; cathedral landing connected')
print(json.dumps(rows,indent=2))
