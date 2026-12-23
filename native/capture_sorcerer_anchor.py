from pathlib import Path
import subprocess
from PIL import Image,ImageDraw
ROOT=Path(__file__).resolve().parent
NM='/Applications/ArmGNUToolchain/15.3.rel1/arm-none-eabi/bin/arm-none-eabi-nm'
for version in ['028','029']:
 directory=ROOT.parent/('quarter-rom-v'+version)
 raw=subprocess.check_output([NM,'-n',str(directory/'demo.elf')],text=True)
 names=set('playerClass enemies heading attackActive attackHit attackTime logicTicks travel moving fx fz px pz'.split());lines=[]
 for line in raw.splitlines():
  f=line.split()
  if len(f)==3 and f[2] in names:lines.append('#define S_'+f[2]+' 0x'+f[0]);names.remove(f[2])
 assert not names
 (ROOT/'build/sorcerer-anchor-symbols.h').write_text('\n'.join(lines)+'\n')
 subprocess.run(['clang','-O2','-I/tmp/mgba-0.10.5/include','-I/tmp/mgba-build/include','sorcerer_anchor_capture.c','-L/tmp/mgba-build','-lmgba','-Wl,-rpath,/tmp/mgba-build','-o','build/sorcerer-anchor-capture'],cwd=ROOT,check=True)
 result=subprocess.run(['build/sorcerer-anchor-capture',str(directory/f'Diablo-Quarter-v0.{version[1:]}.gba'),str(ROOT/'build'/f'sorcerer-v{version}')],cwd=ROOT,capture_output=True,text=True)
 (ROOT/'build'/f'sorcerer-v{version}.log').write_text(result.stdout+result.stderr);result.check_returncode();print(version,result.stdout.strip())
frames=[];durations=[]
for state,count,label,duration in [(0,8,'IDLE',200),(1,8,'WALK',125),(2,12,'CAST',50)]:
 for n in range(count):
  canvas=Image.new('RGB',(800,450),(20,20,25));draw=ImageDraw.Draw(canvas)
  for col,version in enumerate(['028','029']):
   native=Image.open(ROOT/'build'/f'sorcerer-v{version}-s{state}-d4-f{n:02d}.ppm')
   crop=native.crop((80,20,160,110)).resize((400,450),Image.Resampling.NEAREST)
   canvas.paste(crop,(col*400,0));draw.rectangle((col*400,0,col*400+399,25),fill=(20,20,25));draw.text((col*400+10,8),'v0.'+version[1:]+(' / BEFORE / ' if col==0 else ' / AFTER / ')+label,fill='white')
   draw.line((col*400,385,col*400+399,385),fill=(90,180,110))
  frames.append(canvas);durations.append(duration)
frames[0].save(ROOT/'build/sorcerer-foot-before-after.gif',save_all=True,append_images=frames[1:],duration=durations,loop=0)
frames[4].save(ROOT/'build/sorcerer-foot-before-after.png')
