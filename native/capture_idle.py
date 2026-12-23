from pathlib import Path
import subprocess
from PIL import Image,ImageDraw
ROOT=Path(__file__).resolve().parent;NM='/Applications/ArmGNUToolchain/15.3.rel1/arm-none-eabi/bin/arm-none-eabi-nm'
for version in ['031','032']:
 directory=ROOT.parent/('quarter-rom-v'+version);raw=subprocess.check_output([NM,'-n',str(directory/'demo.elf')],text=True)
 wanted=set('playerClass enemies heading logicTicks floorCached'.split());lines=[]
 for line in raw.splitlines():
  f=line.split()
  if len(f)==3 and f[2] in wanted:lines.append('#define S_'+f[2]+' 0x'+f[0]);wanted.remove(f[2])
 assert not wanted;(ROOT/'build/idle-symbols.h').write_text('\n'.join(lines)+'\n')
 subprocess.run(['clang','-O2','-I/tmp/mgba-0.10.5/include','-I/tmp/mgba-build/include','idle_capture.c','-L/tmp/mgba-build','-lmgba','-Wl,-rpath,/tmp/mgba-build','-o','build/idle-capture'],cwd=ROOT,check=True)
 result=subprocess.run(['build/idle-capture',str(directory/f'Diablo-Quarter-v0.{version[1:]}.gba'),str(ROOT/'build'/f'idle-v{version}')],cwd=ROOT,capture_output=True,text=True)
 (ROOT/'build'/f'idle-v{version}.log').write_text(result.stdout+result.stderr);result.check_returncode();print(version,result.stdout.strip(),flush=True)
for cls,label,count in [(0,'warrior',10),(2,'sorcerer',8)]:
 frames=[]
 for frame in range(count):
  canvas=Image.new('RGB',(800,460),(20,20,25));d=ImageDraw.Draw(canvas)
  for col,v in enumerate(['031','032']):
   im=Image.open(ROOT/'build'/f'idle-v{v}-c{cls}-d4-f{frame:02}.ppm').crop((80,20,160,106)).resize((400,430),Image.Resampling.NEAREST)
   canvas.paste(im,(col*400,30));d.text((col*400+10,8),f'v0.{v[1:]} / {label.upper()} / FRAME {frame+1}',fill='white')
  frames.append(canvas)
 frames[0].save(ROOT/'build'/f'{label}-idle-fix.gif',save_all=True,append_images=frames[1:],duration=200,loop=0)
 frames[4].save(ROOT/'build'/f'{label}-idle-fix.png')
