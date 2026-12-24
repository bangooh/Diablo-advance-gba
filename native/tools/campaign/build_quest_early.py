"""Extract RND6, Banner1/2 and the authoritative Banner2 guard group."""
from pathlib import Path
import sys, struct, hashlib, json, re
root=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(root/'tools'),str(root/'tools/vendor/mpyq'),str(root/'tools/campaign')]
import mpyq
from mpq_read import read_mpq
from native_tables import retail
arc=mpyq.MPQArchive(sys.argv[1],listfile=False)
raw=read_mpq(arc,r'Levels\L1Data\L1.TIL')
tiles=[0]*4+[v+1 for v in struct.unpack('<'+'H'*(len(raw)//2),raw)]
if (root/'dungeon.json').exists():
 recipe=json.loads((root/'dungeon.json').read_text())
 conv,ids=recipe['conversion'],recipe['ids']
 kinds={}
 for i,(native,*_) in enumerate(json.loads((root/'roster.json').read_text())['actors'],6):
  kinds.setdefault(native,i)
else:
    source=retail((root/'reference/monstdat.cpp').read_text())
    conv=[v.strip() for v in re.sub(r'//[^\n]*','',source.split('char MonstConvTbl[] = {',1)[1].split('};',1)[0]).split(',') if v.strip()]
    enums=(root/'reference/gameplay/native/enums.h').read_text().split('typedef enum _monster_id {',1)[1].split('} _monster_id;',1)[0]
    ids={name:int(value,0) for name,value in re.findall(r'(MT_\w+)\s*=\s*(0x[0-9A-Fa-f]+|\d+)',enums)}
    kinds={}
    for row in json.loads((root/'campaign/monster-catalog.json').read_text())['records']:kinds.setdefault(row['native_id'],row['kind'])
out=['#pragma once','/* Native L1 macros and Banner2 guards. Rebuild with tools/campaign/build_quest_early.py. */']
for name,key,side in [('Rnd6','butcher_room',6),('Banner1','banner1',8),('Banner2','banner2',8)]:
 d=read_mpq(arc,'Levels\\L1Data\\'+name+'.DUN');a=struct.unpack('<'+'H'*(len(d)//2),d);w,h=a[:2];n=w*h
 assert w==h==side
 m=a[2:2+n];assert max(m)<256 and struct.pack('<'+'H'*(2+n),w,h,*m)==d[:4+2*n]
 out.append('/* '+name+'.DUN SHA256 '+hashlib.sha256(d).hexdigest()+' */')
 out.append('static const u8 '+key+('[6][6]' if side==6 else '[64]')+'={')
 for y in range(h):
  nums=','.join(map(str,m[y*w:y*w+w]))
  out.append(' '+('{'+nums+'}' if side==6 else nums)+',')
 out.append('};')
 if name=='Rnd6':
  anchors=[]
  for y in range(h*2):
   for x in range(w*2):
    if tiles[m[x//2+w*(y//2)]*4+(y%2)*2+x%2]==367:anchors.append((x,y))
  assert anchors==[(3,3)]
 if name=='Banner2':
  rows=[(i%(2*w),i//(2*w),v) for i,v in enumerate(a[2+5*n:2+9*n]) if v]
  assert rows[-1]==(7,12,124) and conv[123]=='0'
  guards=[(x,y,kinds[ids[conv[v-1]]]) for x,y,v in rows[:-1]]
  assert len(guards)==28
  print('Banner2 guards',guards)
  out.append('/* The trailing code 124 is Snotspill, handled separately as actor 79. */')
  out.append('static const u8 banner_guards[][3]={')
  for i in range(0,len(guards),7):out.append(' '+','.join('{%d,%d,%d}'%g for g in guards[i:i+7])+',')
  out.append('};')
(root/'campaign/quest_early_assets.h').write_text('\n'.join(out)+'\n')
