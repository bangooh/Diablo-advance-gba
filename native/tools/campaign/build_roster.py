import sys,json,re,struct
from pathlib import Path
R=Path(__file__).resolve().parents[2]
from native_tables import retail,table
if (R/'roster.json').exists():
 from native_tables import recipe_tables
 rows,_=recipe_tables(R)
else:
 rows=table(retail((R/'reference/monstdat.cpp').read_text()),'MonsterData monsterdata[] = {')
catalog=json.loads((R/'campaign/monster-catalog.json').read_text())['records'];families=[];cost=[800]*6;family=[0,1,2,3,4,5];h=[]
for r in catalog:
 v=rows[r['native_id']];path=v[2]
 if path not in families:families.append(path)
 family.append(6+families.index(path));cost.append(int(v[1]))
 name=re.sub(r'[^A-Z0-9]+','_',r['name'].upper()).strip('_')
 if sum(t['name']==r['name'] for t in catalog)>1:name+='_'+str(r['native_id'])
 h.append('#define CAMPAIGN_MONSTER_'+name+' '+str(r['kind']))
h+=['static const u16 campaignMonsterCost[]={'+','.join(map(str,cost))+'};','static const u8 campaignMonsterFamily[]={'+','.join(map(str,family))+'};']
def resist(expr):
 names=['MAGIC','FIRE','LIGHTNING']
 return sum((1<<i) for i,n in enumerate(names) if 'IMMUNE_'+n in expr)|sum((8<<i) for i,n in enumerate(names) if 'RESIST_'+n in expr)
for label,field,convert in [('Intelligence',18,int),('Undead',28,lambda x:int(x=='MC_UNDEAD')),('Resist',29,resist),('HellResist',30,resist),('SpecialImpact',24,int),('ChargeMin',25,int),('ChargeMax',26,int)]:
 vals=[0]*6+[convert(str(r['intelligence']) if field==18 and 'intelligence' in r else r['resist'] if field in (29,30) and 'resist' in r else rows[r['native_id']][field]) for r in catalog]
 h.append('static const u8 campaignMonster'+label+'[]={'+','.join(map(str,vals))+'};')
demons=[0]*6+[int(rows[r['native_id']][28]=='MC_DEMON') for r in catalog]
(R/'campaign/monster_classes.h').write_text('/* Retail MC_DEMON, mapped through campaign native_id. */\nstatic const u8 campaignMonsterDemon[]={'+','.join(map(str,demons))+'};\n')
(R/'campaign/monster_roster.h').write_text('\n'.join(h)+'\n')
# Source-authored quadrant macro maps, guards and switches.
kind={98:'BLACK_KNIGHT',101:'BLOOD_KNIGHT',108:'HELL_SPAWN',109:'HELL_SPAWN',113:'ADVOCATE',115:'THE_DARK_LORD'}
h=['/* Native DUN coordinates, cropped world origins supplied by L4 generator. */']
guards=[];levers=[]
for q,name in enumerate(['diab1','diab2a','diab3a','diab4a']):
 b=(R/f'campaign-assets/Levels/L4Data/{name}.DUN').read_bytes();v=struct.unpack('<'+'H'*(len(b)//2),b);w,hh=v[:2]
 for i,n in enumerate(v[2+5*w*hh:2+9*w*hh]):
  if n:guards.append('{%d,%d,%d,CAMPAIGN_MONSTER_%s}'%(q,i%(2*w),i//(2*w),kind[n]))
 for i,n in enumerate(v[2+9*w*hh:2+13*w*hh]):
  if n==51:levers.append('{%d,%d,%d}'%(q,i%(2*w),i//(2*w)))
for name in ['diab2b','diab3b','diab4b']:
 b=(R/f'campaign-assets/Levels/L4Data/{name}.DUN').read_bytes();v=struct.unpack('<'+'H'*(len(b)//2),b);w,hh=v[:2]
 h.append('static const u8 campaign_'+name+'[]={'+','.join(map(str,v[2:2+w*hh]))+'};')
h+=['static const u8 campaignFinalGuards[][4]={'+','.join(guards)+'};','static const u8 campaignFinalLevers[][3]={'+','.join(levers)+'};']
(R/'campaign/finale_assets.h').write_text('\n'.join(h)+'\n')
print(len(guards),'guards',len(levers),'levers')
