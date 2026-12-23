from pathlib import Path
import os,shlex,shutil,subprocess
from PIL import Image,ImageDraw
R=Path(__file__).resolve().parent
nm=os.getenv('ARM_NM') or shutil.which('arm-none-eabi-nm') or '/Applications/ArmGNUToolchain/15.3.rel1/arm-none-eabi/bin/arm-none-eabi-nm'
raw=subprocess.check_output([nm,'-n','demo.elf'],cwd=R,text=True);names=set('px pz fx fz yaw heading enemies playerClass playerHealth renderFrames activeMonsters floorCached openDoors projectileShots magicCasts quickPage dungeonFloorNumber'.split());lines=[]
for line in raw.splitlines():
 f=line.split()
 if len(f)==3 and f[2] in names:lines.append('#define S_'+f[2]+' 0x'+f[0]);names.remove(f[2])
assert not names,names
(R/'build/terrain-symbols.h').write_text('\n'.join(lines)+'\n')
cc=os.getenv('CC','clang')
cflags=shlex.split(os.getenv('MGBA_CFLAGS','-I/tmp/mgba-0.10.5/include -I/tmp/mgba-build/include'))
libs=shlex.split(os.getenv('MGBA_LIBS','-L/tmp/mgba-build -lmgba -Wl,-rpath,/tmp/mgba-build'))
subprocess.run([cc,'-O2',*cflags,'terrain_emulator_test.c',*libs,'-o','build/terrain-emulator-test'],cwd=R,check=True)
p=subprocess.run(['build/terrain-emulator-test'],cwd=R,capture_output=True,text=True);(R/'build/terrain-emulator.log').write_text(p.stdout+p.stderr);print(p.stdout+p.stderr,flush=True);p.check_returncode()
labels=[('start','START / L1 FLOOR'),('start-facing-wall','NATIVE L1 WALLS'),('door2-closed','CLOSED DOOR'),('door2-open','OPEN DOOR')]
sheet=Image.new('RGB',(960,700),(20,20,25));draw=ImageDraw.Draw(sheet)
for i,(name,title) in enumerate(labels):
 x=(i%2)*480;y=(i//2)*350;draw.text((x+12,y+9),title,fill='white');sheet.paste(Image.open(R/'build'/('terrain-'+name+'.ppm')).resize((480,320),Image.Resampling.NEAREST),(x,y+30))
sheet.save(R/'build/terrain-comparison.png')
ims=[Image.open(R/'build'/f'terrain-rotation-{k:02d}.ppm').resize((720,480),Image.Resampling.NEAREST) for k in range(24)]
ims[0].save(R/'build/terrain-rotation.gif',save_all=True,append_images=ims[1:],duration=50,loop=0)
