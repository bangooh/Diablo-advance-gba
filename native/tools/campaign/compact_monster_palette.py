"""Lossless palette sharing: merge source indices only if EVERY body variant
maps them to the identical existing GBA display color. No quantization added.
"""
from pathlib import Path
import re,zlib,json,hashlib,sys
R=Path(__file__).resolve().parents[2];O=R/'build/campaign-palette';O.mkdir(exist_ok=True)
h=(R/'campaign/monster_assets.h').read_text();bank=(R/'campaign/monster-pixels.bin').read_bytes()
arr=lambda name:list(map(int,re.search(name+r'\[\]=\{([^}]+)',h)[1].split(',')))
frames=[list(map(int,re.findall(r'-?\d+',s))) for s in re.findall(r'\{([^{}]+)\}',h.split('monsterFrames[]={')[1].split('};')[0])];sizes=arr('campaignFrameBytes');escapes=arr('campaignFrameEscape')
luts=[bytes(map(int,s.split(','))) for s in re.findall(r'\{([^{}]+)\}',h.split('campaignMonsterLut[][256]={')[1].split('};')[0])]
types=h.split('monsterTypes[]={')[1].split('};')[0].splitlines();parent=list(range(len(luts)));users=[set() for _ in frames]
def root(k):
 while parent[k]!=k:k=parent[k]
 return k
for kind,t in enumerate(types):
 for a,n,r in re.findall(r'\{(\d+),(\d+),(\d+)\}',t):
  for i in range(int(a),int(a)+8*int(n)):users[i].add(kind)
for us in users:
 us=sorted(us)
 for k in us[1:]:parent[root(k)]=root(us[0])
components={}
for k in range(6,len(luts)):components.setdefault(root(k),[]).append(k)
raw=[zlib.decompress(bank[f[0]:f[0]+n],-15) for f,n in zip(frames,sizes)]
used={k:set() for k in components}
for i,p in enumerate(raw):
 if not users[i] or min(users[i])<6:continue
 u=set(p)-{255};e=escapes[i]
 if e in u:u.remove(e);u.add(255)
 used[root(min(users[i]))]|=u
maps={};newlut=list(luts);counts=[]
for family,ks in components.items():
 sigs={};mapping=bytearray(256)
 for c in sorted(used[family]):
  sig=bytes(luts[k][c] for k in ks)
  if sig not in sigs:sigs[sig]=len(sigs)
  mapping[c]=sigs[sig]
 assert len(sigs)<256
 maps[family]=mapping
 for n,k in enumerate(ks):
  lut=bytearray(256)
  for sig,index in sigs.items():lut[index]=sig[n]
  newlut[k]=bytes(lut)
 counts.append(dict(types=ks,source_colors=len(used[family]),exact_colors=len(sigs)))
newbank=bytearray();seen={};newsizes=[];newescape=[];digest=hashlib.sha256();visual=hashlib.sha256();checked=0
for i,p in enumerate(raw):
 if users[i] and min(users[i])>=6:
  table=bytearray(maps[root(min(users[i]))]);table[escapes[i]]=table[255];table[255]=255;np=p.translate(table)
  for k in sorted(users[i]):
   before=bytearray(luts[k]);before[escapes[i]]=before[255];before[255]=255
   after=bytearray(newlut[k]);after[255]=255
   expected=p.translate(before);assert np.translate(after)==expected;visual.update(expected);checked+=1
  p=np;newescape.append(255)
 else:newescape.append(escapes[i])
 digest.update(p);packed=zlib.compress(p,9)[2:-4]
 if packed not in seen:seen[packed]=len(newbank);newbank.extend(packed)
 frames[i][0]=seen[packed];newsizes.append(len(packed))
def replace(name,text,values):return re.sub(r'('+re.escape(name)+r'\[\]=\{).*?(\};)',lambda m:m[1]+values+m[2],text,count=1,flags=re.S)
h=replace('monsterFrames',h,','.join('{'+','.join(map(str,f))+'}' for f in frames));h=replace('campaignFrameBytes',h,','.join(map(str,newsizes)));h=replace('campaignFrameEscape',h,','.join(map(str,newescape)))
h=re.sub(r'(campaignMonsterLut\[\]\[256\]=\{).*?(\};)',lambda m:m[1]+','.join('{'+','.join(map(str,l))+'}' for l in newlut)+m[2],h,count=1,flags=re.S)
(O/'monster_assets.h').write_text(h);(O/'monster-pixels.bin').write_bytes(newbank)
report=dict(original_bytes=len(bank),bytes=len(newbank),saved=len(bank)-len(newbank),families=counts,visual_checks=checked,visual_hash=visual.hexdigest(),source_pixel_hash=digest.hexdigest(),sha256=hashlib.sha256(newbank).hexdigest());(O/'report.json').write_text(json.dumps(report,indent=2));print(json.dumps(report,indent=2))

if '--apply' in sys.argv:
 (R/'campaign/monster_assets.h').write_text(h)
 (R/'campaign/monster-pixels.bin').write_bytes(newbank)
 catalog=json.loads((R/'campaign/monster-catalog.json').read_text())
 catalog.update(bytes=len(newbank),source_pixel_hash=report['source_pixel_hash'],sha256=report['sha256'])
 (R/'campaign/monster-catalog.json').write_text(json.dumps(catalog,indent=2)+'\n')
 (R/'campaign/palette-sharing.json').write_text(json.dumps(report,indent=2)+'\n')
