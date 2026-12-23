from pathlib import Path
import subprocess
from PIL import Image,ImageDraw
ROOT=Path(__file__).resolve().parent
NM='/Applications/ArmGNUToolchain/15.3.rel1/arm-none-eabi/bin/arm-none-eabi-nm'
raw=subprocess.check_output([NM,'-n',str(ROOT/'demo.elf')],text=True)
names=set('px pz yaw heading logicTicks enemies rng playerClass projectileShots projectileHits renderFrames'.split());lines=[]
for line in raw.splitlines():
 f=line.split()
 if len(f)==3 and f[2] in names:lines.append('#define S_'+f[2]+' 0x'+f[0]);names.remove(f[2])
assert not names,names
(ROOT/'build/ranged-symbols.h').write_text('\n'.join(lines)+'\n')
subprocess.run(['clang','-O2','-I/tmp/mgba-0.10.5/include','-I/tmp/mgba-build/include','ranged_emulator_test.c','-L/tmp/mgba-build','-lmgba','-Wl,-rpath,/tmp/mgba-build','-o','build/ranged-emulator-test'],cwd=ROOT,check=True)
r=subprocess.run(['build/ranged-emulator-test'],cwd=ROOT,capture_output=True,text=True)
(ROOT/'build/ranged-emulator-test.log').write_text(r.stdout+r.stderr);print(r.stdout+r.stderr);r.check_returncode()
names=['WARRIOR / SWORD','ROGUE / BOW','SORCERER / FIREBOLT']
sheet=Image.new('RGB',(960,350*3),(20,20,25));draw=ImageDraw.Draw(sheet)
for cls,name in enumerate(names):
 for face,tag in enumerate(['back','front']):
  draw.text((face*480+10,cls*350+9),name+' / '+tag.upper(),fill='white')
  sheet.paste(Image.open(ROOT/'build'/f'class-{cls}-{tag}.ppm').resize((480,320),Image.Resampling.NEAREST),(face*480,cls*350+30))
sheet.save(ROOT/'build/classes-comparison.png')
frames=[]
for n in range(36):
 canvas=Image.new('RGB',(960,350),(20,20,25));draw=ImageDraw.Draw(canvas)
 for col,cls in enumerate([1,2]):
  draw.text((col*480+10,9),names[cls]+' / actual ROM',fill='white')
  canvas.paste(Image.open(ROOT/'build'/f'attack-class{cls}-{n:02}.ppm').resize((480,320),Image.Resampling.NEAREST),(col*480,30))
 frames.append(canvas)
frames[0].save(ROOT/'build/ranged-attacks.gif',save_all=True,append_images=frames[1:],duration=50,loop=0)
frames[6].save(ROOT/'build/ranged-attacks.png')
