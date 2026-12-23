import sys,re,json
from pathlib import Path
from collections import defaultdict
sys.path.insert(0,'tools/campaign')
from native_tables import retail,table
P=Path('../diablo-gba-reference/game-source')
text=(P/'source_assets/monster_catalog/monstdat.cpp').read_text(); native=table(retail(text),'MonsterData monsterdata[] = {'); raw=table(text,'MonsterData monsterdata[] = {')
avail=re.findall(r'MAT_\w+',re.search(r'char MonstAvailTbl\[\] = \{(.*?)\};',retail(text),re.S)[1]);assert len(native)==len(avail)
s=(P/'tools/pack_cathedral_monsters.py').read_text();env=dict(rows=raw,json=json);exec(s[s.index('ids=[0,8'):s.index('catalog_only =')],env)
excluded=(6,29,33,41,42,43,46,47,48)
# Use full row identity to bridge raw HELLFIRE-inclusive IDs to retail IDs.
family={}
for k,(i,f) in enumerate(zip(env['ids'],env['families'])):
 if k not in excluded:family[next(j for j,r in enumerate(native) if r[2]==raw[i][2] and r[10]==raw[i][10])]=f
for name in ['Fiend','Gloom','Cave Viper','Fire Drake','Gold Viper','Azure Drake']:
 i=next(i for i,r in enumerate(native) if json.loads(r[10])==name);family[i]=0 if name in ('Fiend','Gloom') else 5
extra={'AI_ZOMBIE':0,'AI_FALLEN':2,'AI_SCAV':4,'AI_SKELBOW':0,'AI_SNEAK':2,'AI_BAT':0,'AI_GOATBOW':4,'AI_ACID':4,'AI_FAT':0,'AI_MAGMA':1,'AI_STORM':2,'AI_GARG':5,'AI_MEGA':4,'AI_SUCC':0,'AI_COUNSLR':1}
for i,a in enumerate(avail):
 if a!='MAT_NEVER' and i not in family:family[i]=extra[native[i][16]]
def bounds(groups,cap):
 # Exhaustive DP over selected cost/count and cheapest unselected group.
 # Terminal subset is reachable iff no remaining group fits, or cap reached.
 states={(0,0,99999)}
 for costs in groups:
  nxt=set();low=min(costs)
  for used,n,m in states:
   nxt.add((used,n,min(m,low)))
   if n<cap:
    for c in set(costs):
     if used+c<=3614:nxt.add((used+c,n+1,m))
  states=nxt
 ns=[n for u,n,m in states if n==cap or m>3614-u]
 return [min(ns),max(ns)]
result=[]
for f in range(1,16):
 ids=[i for i,r in enumerate(native) if avail[i]!='MAT_NEVER' and int(r[11])//2+1<=f<=int(r[12])//2+1]
 groups=defaultdict(list)
 for i in ids:groups[family[i]].append(int(native[i][1]))
 row=dict(floor=f,candidates=len(ids),original=bounds([[int(native[i][1])] for i in ids],15),port=bounds(list(groups.values()),6),names=[json.loads(native[i][10])+' ['+str(i)+']' for i in ids])
 result.append(row);print(f,len(ids),row['original'],row['port'],flush=True)
Path('build/roster-analysis.json').write_text(json.dumps(result,indent=2))
sys.path.insert(0,str(P/'tools'))
from pack_difficulty import enum_ids
from itertools import product
enums=enum_ids((P/'source_assets/item_catalog/enums.h').read_text()); uniques=table(retail(text),'UniqMonstStruct UniqMonst[] = {')[10:]
for row in result:
 f=row['floor'];ui=[u for u in uniques if int(u[3])==f and avail[enums[u[0]]]!='MAT_NEVER'];bases={enums[u[0]] for u in ui}
 ids=[i for i,r in enumerate(native) if avail[i]!='MAT_NEVER' and (int(r[11])//2+1<=f<=int(r[12])//2+1 or i in bases)]
 groups=defaultdict(list)
 for i in ids:groups[family[i]].append(i)
 counts=set()
 for choices in product(*[[None]+v for v in groups.values()]):
  chosen=[i for i in choices if i is not None];remain=3614-sum(int(native[i][1]) for i in chosen)
  if remain<0:continue
  if len(chosen)<6 and any(any(int(native[i][1])<=remain for i in groups[g]) for g,i in zip(groups,choices) if i is None):continue
  eligible=set(chosen)&bases
  if not eligible:counts.add(len(chosen))
  for i in eligible:counts.add(len(chosen)-int((4 if family[i]==3 else 3) in {family[j] for j in chosen}))
 row.update(port_candidates=len(ids),port_normal_after_unique_reservation=[min(counts),max(counts)],ordinary_unique_candidates=len(ui),unique_names=[json.loads(u[1]) for u in ui])
 print('FINAL',f,row['candidates'],row['original'],len(ids),row['port_normal_after_unique_reservation'],len(ui))
Path('build/roster-analysis.json').write_text(json.dumps(result,indent=2))
print('F16 uniques',[(json.loads(u[1]),u[0]) for u in uniques if int(u[3])==16 and avail[enums[u[0]]]!='MAT_NEVER'])
