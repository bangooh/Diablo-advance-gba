from pathlib import Path
import os,subprocess,shlex
R=Path(__file__).resolve().parent;os.chdir(R)
names=set('px pz fx fz yaw heading enemies playerClass playerHealth renderFrames activeMonsters floorCached openDoors projectileShots magicCasts quickPage dungeonFloorNumber'.split())
for label in ['baseline','cutaway','cutaway-half']:
 symbols={l.split()[2]:l.split()[0] for l in (R/'build'/f'{label}-symbols.txt').read_text().splitlines() if len(l.split())==3}
 (R/'build/terrain-symbols.h').write_text('\n'.join('#define S_'+s+' 0x'+symbols[s] for s in sorted(names)))
 subprocess.run(['cc','-O2',*shlex.split(os.environ.get('MGBA_CFLAGS','')),'cutaway_emulator_test.c',*shlex.split(os.environ.get('MGBA_LIBS','-lmgba')),'-o','build/cutaway-emulator-test'],check=True)
 output=subprocess.check_output(['build/cutaway-emulator-test',f'Diablo-Quarter-v0.87-{label}.gba'],text=True)
 (R/'build'/f'{label}-benchmark.txt').write_text(output);print(label,output,flush=True)
 for p in (R/'build').glob('terrain-*.ppm'):p.rename(p.with_name(label+'-'+p.name))
