"""Replay the user's gameplay state in both ROMs without copying old RAM code."""
from pathlib import Path
import argparse,hashlib,json,struct,subprocess,zlib
from PIL import Image,ImageDraw
ROOT=Path(__file__).resolve().parent
ap=argparse.ArgumentParser();ap.add_argument('state',type=Path);ap.add_argument('--previous',type=Path,default=ROOT.parent/'quarter-rom-v028');args=ap.parse_args()
args.previous=args.previous.resolve();args.state=args.state.resolve()
names='px pz fx fz yaw heading travel moving attackTime attackActive attackHit flash prevKeys hits rng logicRemainder logicTicks playerHealth kills activeMonsters renderedMonsters playerClass'.split()
nm='/Applications/ArmGNUToolchain/15.3.rel1/arm-none-eabi/bin/arm-none-eabi-nm';rows=[];enemies=[]
for folder in [args.previous,ROOT]:
 raw=subprocess.check_output([nm,'-n',str(folder/'demo.elf')],text=True)
 values={f[2]:int(f[0],16) for line in raw.splitlines() if len(f:=line.split())==3}
 rows.append('{'+','.join(hex(values[n]) for n in names)+'}');enemies.append(hex(values['enemies']))
(ROOT/'build/replay-symbols.h').write_text('enum {'+','.join('G_'+n for n in names)+',REPLAY_FIELDS};\nstatic const unsigned replaySymbols[2][REPLAY_FIELDS]={'+','.join(rows)+'};\nstatic const unsigned replayEnemies[2]={'+','.join(enemies)+'};\n')
raw=args.state.read_bytes();state_hash=hashlib.sha256(raw).hexdigest()
if raw[:8]==b'\x89PNG\r\n\x1a\n':
 at=8;payload=None
 while at<len(raw):
  size=struct.unpack_from('>I',raw,at)[0];tag=raw[at+4:at+8]
  if tag==b'gbAs':payload=zlib.decompress(raw[at+8:at+8+size])
  at+=size+12
 assert payload is not None;raw=payload
assert len(raw)==0x61000
old_rom=args.previous/'Diablo-Quarter-v0.28.gba'
assert struct.unpack_from('<I',raw,8)[0]==zlib.crc32(old_rom.read_bytes()),'Source ROM CRC mismatch'
(ROOT/'build/user-state.raw').write_bytes(raw)
subprocess.run(['clang','-O2','-I/tmp/mgba-0.10.5/include','-I/tmp/mgba-build/include','scavenger_replay.c','-L/tmp/mgba-build','-lmgba','-Wl,-rpath,/tmp/mgba-build','-o','build/state-replay'],cwd=ROOT,check=True)
with (ROOT/'build/state-replay.jsonl').open('w') as log, (ROOT/'build/state-replay-check.log').open('w') as errors:subprocess.run(['build/state-replay',str(old_rom),str(ROOT/'Diablo-Quarter-v0.30.gba'),'build/user-state.raw'],cwd=ROOT,stdout=log,stderr=errors,check=True)
data=(ROOT/'build/state-world.bin').read_bytes();world=dict(zip(names,struct.unpack_from('<'+'I'*len(names),data)))
fixture={'source_name':args.state.name,'source_sha256':state_hash,'source_rom_crc32':hex(zlib.crc32(old_rom.read_bytes())),'globals':world,'enemy_struct_bytes':40,'enemies_hex':data[4*len(names):].hex()}
(ROOT/'scavenger-world-fixture.json').write_text(json.dumps(fixture,indent=2)+'\n')
frames=[]
for n in range(21):
 canvas=Image.new('RGB',(960,350),(20,20,25));draw=ImageDraw.Draw(canvas)
 for col,tag in enumerate(['before','after']):
  im=Image.open(ROOT/'build'/f'movement-{tag}-{n:02d}.ppm').resize((480,320),Image.Resampling.NEAREST)
  canvas.paste(im,(col*480,30));draw.text((col*480+10,10),f'{"v0.28 BLOCKED" if col==0 else "v0.30 FIXED"} - DOWN + LEFT',fill='white')
 frames.append(canvas)
frames[0].save(ROOT/'build/movement-comparison.gif',save_all=True,append_images=frames[1:],duration=100,loop=0)
frames[-1].save(ROOT/'build/movement-comparison.png')
print((ROOT/'build/state-replay.jsonl').read_text())
