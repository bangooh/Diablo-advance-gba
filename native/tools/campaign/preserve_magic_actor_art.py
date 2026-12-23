"""Preserve approved actor fringe edits when rebuilding the base magic bank.
Run after source_sprite_audit.py and clean_sprite_fringe.py, before compression.
Each correction checks its expected regenerated value; other art stays intact.
"""
from pathlib import Path
import json,hashlib,re
R=Path(__file__).resolve().parents[2]
p=json.loads((R/'tools/campaign/magic-actor-corrections.json').read_text())
bank=bytearray((R/'magic-pixels.bin').read_bytes())
for offset,generated,approved in p['changes']:
 assert bank[offset] in (generated,approved),(offset,bank[offset],generated)
 bank[offset]=approved
assert hashlib.sha256(bank[:p['prefix_bytes']]).hexdigest()==p['prefix_sha256']
(R/'magic-pixels.bin').write_bytes(bank)
sha=hashlib.sha256(bank).hexdigest();meta=json.loads((R/'magic-manifest.json').read_text());meta['sha256']=sha
meta['actor_corrections']='tools/campaign/magic-actor-corrections.json'
(R/'magic-manifest.json').write_text(json.dumps(meta,indent=2)+'\n')
a=R/'magic_bank.s';a.write_text(re.sub(r'^@ SHA256 [0-9a-f]+','@ SHA256 '+sha,a.read_text()))
print('PASS approved original magic prefix preserved:',p['prefix_bytes'],'bytes')
