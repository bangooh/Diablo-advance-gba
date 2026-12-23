from pathlib import Path
import json,subprocess
from PIL import Image,ImageDraw
ROOT=Path(__file__).resolve().parent
NM='/Applications/ArmGNUToolchain/15.3.rel1/arm-none-eabi/bin/arm-none-eabi-nm'
counts=[m['frames'][4] for m in json.loads((ROOT/'monster-manifest.json').read_text())['roster']]
for version in ['030','032']:
 directory=ROOT.parent/('quarter-rom-v'+version)
 raw=subprocess.check_output([NM,'-n',str(directory/'demo.elf')],text=True)
 names=set('px pz fx fz yaw heading enemies renderFrames floorCached'.split());lines=[]
 for line in raw.splitlines():
  f=line.split()
  if len(f)==3 and f[2] in names:lines.append('#define S_'+f[2]+' 0x'+f[0]);names.remove(f[2])
 assert not names;lines.append('static const int deathFrames[]={'+','.join(map(str,counts))+'};')
 (ROOT/'build/corpse-symbols.h').write_text('\n'.join(lines)+'\n')
 subprocess.run(['clang','-O2','-I/tmp/mgba-0.10.5/include','-I/tmp/mgba-build/include','corpse_capture.c','-L/tmp/mgba-build','-lmgba','-Wl,-rpath,/tmp/mgba-build','-o','build/corpse-capture'],cwd=ROOT,check=True)
 result=subprocess.run(['build/corpse-capture',str(directory/f'Diablo-Quarter-v0.{version[1:]}.gba'),str(ROOT/'build'/f'corpse-v{version}'),'1' if version in ('030','032') else '0'],cwd=ROOT,capture_output=True,text=True)
 (ROOT/'build'/f'corpse-v{version}.log').write_text(result.stdout+result.stderr);print(version,result.stdout+result.stderr,flush=True);result.check_returncode()
frames=[]
for n in range(17):
 canvas=Image.new('RGB',(960,350),(20,20,25));draw=ImageDraw.Draw(canvas)
 for col,v in enumerate(['030','032']):
  native=Image.open(ROOT/'build'/f'corpse-v{v}-spin-{n:02}.ppm');canvas.paste(native.resize((480,320),Image.Resampling.NEAREST),(col*480,30))
  draw.text((col*480+10,10),'v0.'+v[1:]+(' / PER-PIXEL GROUND' if col==0 else ' / OPTIMIZED GROUND'),fill='white')
 frames.append(canvas)
frames[0].save(ROOT/'build/corpse-rotation.gif',save_all=True,append_images=frames[1:],duration=120,loop=0)
frames[4].save(ROOT/'build/corpse-rotation.png')
