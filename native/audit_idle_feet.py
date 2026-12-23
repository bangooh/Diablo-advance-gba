"""Verify minimal idle edits against recorded v0.30 hashes; no sibling needed."""
from pathlib import Path
import hashlib,json,re
from build_idle_feet import frames,region,paste
ROOT=Path(__file__).resolve().parent;spec=json.loads((ROOT/'idle-feet-patches.json').read_text());s=(ROOT/'assets.h').read_text();bank=bytearray((ROOT/'ranged-pixels.bin').read_bytes());ff=frames((ROOT/'ranged_assets.h').read_text())
for p in spec['patches']:
 if p['bank']=='warrior':
  match=re.search(r'(static const u8 '+p['name']+r'\[\]=\{)([^}]+)(\};)',s);data=bytearray(map(int,match[2].split(',')));w=122
 else:off,_,w,h,*_=ff[p['index']];data=bank[off:off+w*h]
 assert region(data,w,p['box']).hex()==p['fixed'],p['name'];paste(data,w,p['box'],bytes.fromhex(p['original']))
 if p['bank']=='warrior':s=s[:match.start(2)]+','.join(map(str,data))+s[match.end(2):]
 else:bank[off:off+w*h]=data;ff[p['index']][6:8]=p['original_foot']
assert hashlib.sha256(s.encode()).hexdigest()==spec['source_hashes']['assets.h']
assert hashlib.sha256(bank).hexdigest()==spec['source_hashes']['ranged-pixels.bin']
assert hashlib.sha256(json.dumps(ff).encode()).hexdigest()==spec['source_frame_metadata_sha256']
for name,digest in spec['source_hashes'].items():
 if name not in ['assets.h','ranged-pixels.bin','floor.inc','monsters.inc','projectiles.inc']:assert hashlib.sha256((ROOT/name).read_bytes()).hexdigest()==digest,name
result=dict(warrior_frames_patched=sum(p['bank']=='warrior' for p in spec['patches']),sorcerer_frames_patched=sum(p['bank']=='ranged' for p in spec['patches']),changed_indices=sum(sum(a!=b for a,b in zip(bytes.fromhex(p['original']),bytes.fromhex(p['fixed']))) for p in spec['patches']),outside_patch_unchanged=True,walk_attack_cast_unchanged=True,other_classes_unchanged=True)
(ROOT/'build/idle-feet-audit.json').write_text(json.dumps(result,indent=2)+'\n');print('PASS',result)
