from pathlib import Path
import json,subprocess
from PIL import Image,ImageDraw
ROOT=Path(__file__).resolve().parent
NM='/Applications/ArmGNUToolchain/15.3.rel1/arm-none-eabi/bin/arm-none-eabi-nm'
for version in ['027','028']:
 directory=ROOT.parent/('quarter-rom-v'+version)
 raw=subprocess.check_output([NM,'-n',str(directory/'demo.elf')],text=True)
 names=set('playerClass enemies heading attackActive attackHit attackTime logicTicks'.split());lines=[]
 for line in raw.splitlines():
  f=line.split()
  if len(f)==3 and f[2] in names:lines.append('#define S_'+f[2]+' 0x'+f[0]);names.remove(f[2])
 assert not names
 (ROOT/'build/anchor-symbols.h').write_text('\n'.join(lines)+'\n')
 subprocess.run(['clang','-O2','-I/tmp/mgba-0.10.5/include','-I/tmp/mgba-build/include','rogue_anchor_capture.c','-L/tmp/mgba-build','-lmgba','-Wl,-rpath,/tmp/mgba-build','-o','build/anchor-capture'],cwd=ROOT,check=True)
 result=subprocess.run(['build/anchor-capture',str(directory/f'Diablo-Quarter-v0.{version[1:]}.gba'),str(ROOT/'build'/f'anchor-v{version}')],cwd=ROOT,capture_output=True,text=True)
 (ROOT/'build'/f'anchor-v{version}.log').write_text(result.stdout+result.stderr);result.check_returncode();print(version,result.stdout.strip())
frames=[]
for n in [0,0]+list(range(1,13))+[0,0]:
 canvas=Image.new('RGB',(800,450),(20,20,25));draw=ImageDraw.Draw(canvas)
 for col,version in enumerate(['027','028']):
  native=Image.open(ROOT/'build'/f'anchor-v{version}-d4-f{n:02d}.ppm')
  crop=native.crop((80,20,160,110)).resize((400,450),Image.Resampling.NEAREST)
  canvas.paste(crop,(col*400,0));draw.rectangle((col*400,0,col*400+399,25),fill=(20,20,25));draw.text((col*400+10,8),'v0.'+version[1:]+(' / BEFORE' if col==0 else ' / AFTER'),fill='white')
  # A screen-space guide at the idle sole row; it never follows the animation.
  draw.line((col*400,395,col*400+399,395),fill=(90,180,110))
 frames.append(canvas)
frames[0].save(ROOT/'build/rogue-foot-before-after.gif',save_all=True,append_images=frames[1:],duration=100,loop=0)
frames[4].save(ROOT/'build/rogue-foot-before-after.png')
