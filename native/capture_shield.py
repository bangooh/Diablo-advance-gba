from pathlib import Path
import argparse,subprocess
from PIL import Image,ImageDraw
ROOT=Path(__file__).resolve().parent
ap=argparse.ArgumentParser();ap.add_argument('--previous',type=Path,default=ROOT.parent/'quarter-rom-v024');args=ap.parse_args()
nm='/Applications/ArmGNUToolchain/15.3.rel1/arm-none-eabi/bin/arm-none-eabi-nm'
names='px pz yaw heading logicTicks playerHealth enemies'.split()
rows=[]
for folder in [args.previous,ROOT]:
 raw=subprocess.check_output([nm,'-n',str(folder/'demo.elf')],text=True)
 values={f[2]:int(f[0],16) for line in raw.splitlines() if len(f:=line.split())==3}
 rows.append('{'+','.join(hex(values[n]) for n in names)+'}')
(ROOT/'build/shield-symbols.h').write_text('typedef struct {unsigned '+','.join(names)+';} ShieldSymbols;\nstatic const ShieldSymbols shieldSymbols[]={'+','.join(rows)+'};\n')
subprocess.run(['clang','-O2','-I/tmp/mgba-0.10.5/include','-I/tmp/mgba-build/include','shield_capture.c','-L/tmp/mgba-build','-lmgba','-Wl,-rpath,/tmp/mgba-build','-o','build/shield-capture'],cwd=ROOT,check=True)
result=subprocess.check_output(['build/shield-capture',str(args.previous/'Diablo-Quarter-v0.24.gba'),str(ROOT/'Diablo-Quarter-v0.25.gba')],cwd=ROOT,text=True)
(ROOT/'build/shield-capture.log').write_text(result)
canvas=Image.new('RGB',(960,700),(20,20,25));draw=ImageDraw.Draw(canvas)
for row,direction in enumerate([5,1]):
 for col,tag in enumerate(['before','after']):
  im=Image.open(ROOT/'build'/f'shield-{tag}-d{direction}.ppm')
  draw.text((col*480+12,row*350+10),f'{"v0.24 BEFORE" if col==0 else "v0.25 FIXED"} - direction {direction}',fill='white')
  canvas.paste(im.resize((480,320),Image.Resampling.NEAREST),(col*480,row*350+30))
canvas.save(ROOT/'build/shield-comparison.png')
print(result.strip())
