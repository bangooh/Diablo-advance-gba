"""Extract source-authored quest layouts without substituting generated rooms.

Keep DUN monster/object codes unchanged: runtime mapping is a separate adapter.
Reconstruct every macro and layer byte-for-byte before publishing the manifest.
"""
import hashlib,json,struct,sys
from pathlib import Path
R=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(R/'tools'),str(R/'tools/vendor/mpyq')]
import mpyq
from mpq_read import read_mpq
spec=[('L1Data','SKngDO'),('L1Data','SklKng1'),('L1Data','SklKng2'),
      ('L3Data','Foulwatr'),('L1Data','Vile1'),('L1Data','Vile2'),
      ('L2Data','Bonecha1'),('L2Data','Bonecha2')]
arc=mpyq.MPQArchive(sys.argv[1],listfile=False)
out=R/'campaign-assets/quest-regions';out.mkdir(parents=True,exist_ok=True)
header=['/* Native DUN layers. Rebuild with tools/campaign/build_quest_regions.py. */','#pragma once']
report={'source_reference':'b098dfb3c3cbe05e76b55c3446d42dcf1637156e','runtime_connected':False,'maps':[]}
for folder,name in spec:
 path='Levels\\'+folder+'\\'+name+'.DUN';data=read_mpq(arc,path)
 words=struct.unpack('<'+'H'*(len(data)//2),data);w,h=words[:2];n=w*h
 assert 0<w<=40 and 0<h<=40 and len(words)>=2+n
 macros=words[2:2+n];assert max(macros)<256
 key='quest_'+name.lower()
 header.append('static const u8 '+key+'[]={'+','.join(map(str,macros))+'};')
 counts={};layers={}
 for label,start,end in [('monsters',2+5*n,2+9*n),('objects',2+9*n,2+13*n)]:
  if len(words)<end:continue
  rows=[(i%(w*2),i//(w*2),v) for i,v in enumerate(words[start:end]) if v]
  restored=[0]*(4*n)
  for x,y,v in rows:restored[y*w*2+x]=v
  assert tuple(restored)==words[start:end]
  counts[label]=len(rows);layers[label]=rows
  if rows:header.append('static const u16 '+key+'_'+label+'[][3]={'+','.join('{'+','.join(map(str,row))+'}' for row in rows)+'};')
 assert struct.pack('<'+'H'*(2+n),w,h,*macros)==data[:4+2*n]
 (out/(name+'.DUN')).write_bytes(data)
 report['maps'].append(dict(name=name,source=path,width=w,height=h,sha256=hashlib.sha256(data).hexdigest(),counts=counts,layers=layers))
(R/'campaign/quest_region_data.h').write_text('\n'.join(header)+'\n')
(R/'campaign/quest-regions.json').write_text(json.dumps(report,indent=2)+'\n')
for m in report['maps']:print(m['name'],m['width'],m['height'],m['counts'])
print('PASS exact DUN macro/monster/object roundtrip; runtime entry adapters remain separate')

# Retail DUN codes are indices into MonstConvTbl, not campaign monster IDs.
import re
from native_tables import retail
if (R/'dungeon.json').exists():
 recipe=json.loads((R/'dungeon.json').read_text())
 conv,ids=recipe['conversion'],recipe['ids']
 kinds={}
 for i,(native,*_) in enumerate(json.loads((R/'roster.json').read_text())['actors'],6):
  kinds.setdefault(native,i)
else:
 source=retail((R/'reference/monstdat.cpp').read_text())
 conv=[v.strip() for v in re.sub(r'//[^\n]*','',source.split('char MonstConvTbl[] = {',1)[1].split('};',1)[0]).split(',') if v.strip()]
 assert all(v=='0' or re.fullmatch(r'MT_\w+',v) for v in conv)
 enums=(R/'reference/gameplay/native/enums.h').read_text().split('typedef enum _monster_id {',1)[1].split('} _monster_id;',1)[0]
 ids={name:int(value,0) for name,value in re.findall(r'(MT_\w+)\s*=\s*(0x[0-9A-Fa-f]+|\d+)',enums)}
 kinds={}
 for row in json.loads((R/'campaign/monster-catalog.json').read_text())['records']:kinds.setdefault(row['native_id'],row['kind'])
def array(name,values,typ='u8'):
 return 'static const '+typ+' '+name+'[]={'+','.join(map(str,values))+'};'
def guards(name,rows):
 mapped=[(x,y,kinds[ids[conv[code-1]]]) for x,y,code in rows]
 assert len(mapped)<=80
 return 'static const u8 '+name+'[][3]={'+','.join('{'+','.join(map(str,row))+'}' for row in mapped)+'};'
def macros(name):
 data=(out/(name+'.DUN')).read_bytes();w,h=struct.unpack_from('<HH',data)
 return struct.unpack_from('<'+'H'*(w*h),data,4)
water=next(m for m in report['maps'] if m['name']=='Foulwatr')
assert water['counts']['monsters']==38
if (R/'dungeon.json').exists():
 pwater=recipe['water_in']
else:
 pwater=(R/'reference/gameplay/native/drlg_l1.cpp').read_text().split('BYTE PWATERIN',1)[1].split('{',1)[1].split('};',1)[0]
 pwater=list(map(int,re.findall(r'\b\d+\b',re.sub(r'//[^\n]*','',pwater))))
assert pwater[:2]==[6,6] and len(pwater)==74
raw=read_mpq(arc,'Levels\\L1Data\\L1.TIL');tiles=[0]*4+[v+1 for v in struct.unpack('<'+'H'*(len(raw)//2),raw)]
waterheader=['/* Rebuild from pinned native sources with build_quest_regions.py. */',array('questWaterMacros',macros('Foulwatr')),array('questWaterEntrance',pwater[38:]),guards('questWaterGuards',water['layers']['monsters']),
 'static const u16 questL1Macros[][4]={'+','.join('{'+','.join(map(str,tiles[i:i+4]))+'}' for i in range(0,len(tiles),4))+'};']
(R/'campaign/water_assets.h').write_text('\n'.join(waterheader)+'\n')
bone=next(m for m in report['maps'] if m['name']=='Bonecha1')
assert bone['counts']['monsters']==77
boneheader=['/* Source-authored Bone Chamber layout and population. */',array('questBoneClosed',macros('Bonecha1')),array('questBoneOpen',macros('Bonecha2')),guards('questBoneGuards',bone['layers']['monsters'])]
# Keep native object IDs so the adapter can distinguish tome, levers and chests.
boneheader.append('static const u8 questBoneObjects[][3]={'+','.join('{'+','.join(map(str,row))+'}' for row in bone['layers']['objects'] if row[2]!=16)+'};')
(R/'campaign/bone_assets.h').write_text('\n'.join(boneheader)+'\n')
report.pop('runtime_connected')
for m in report['maps']:m['runtime_connected']=m['name'] in ('Foulwatr','SKngDO','SklKng1','SklKng2','Bonecha1','Bonecha2','Vile1','Vile2')
(R/'campaign/quest-regions.json').write_text(json.dumps(report,indent=2)+'\n')
king=next(m for m in report['maps'] if m['name']=='SklKng2')
assert king['counts']['monsters']==74
kh=['/* Native King tomb, entry and object IDs. */',array('questKingEntryMacros',macros('SKngDO')),array('questKingClosed',macros('SklKng2')),array('questKingOpen',macros('SklKng1')),guards('questKingGuards',king['layers']['monsters'])]
kh.append('static const u8 questKingObjects[][3]={'+','.join('{'+','.join(map(str,row))+'}' for row in king['layers']['objects'])+'};')
(R/'campaign/king_assets.h').write_text('\n'.join(kh)+'\n')
vile=next(m for m in report['maps'] if m['name']=='Vile2')
assert vile['counts']['monsters']==36
vh=['/* Native Vile maps and object codes. */',array('questVileClosed',macros('Vile2')),array('questVileOpen',macros('Vile1')),guards('questVileGuards',vile['layers']['monsters'])]
vh.append('static const u8 questVileObjects[][3]={'+','.join('{'+','.join(map(str,row))+'}' for row in vile['layers']['objects'])+'};')
(R/'campaign/vile_assets.h').write_text('\n'.join(vh)+'\n')
