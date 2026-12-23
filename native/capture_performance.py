from pathlib import Path
import sys,os,subprocess,shlex
R=Path(__file__).resolve().parent;os.chdir(R);label=sys.argv[1]
sym={l.split()[2]:l.split()[0] for l in Path('build/'+label+'-symbols.txt').read_text().splitlines() if len(l.split())==3}
names='px pz fx fz yaw heading enemies playerClass playerHealth renderFrames activeMonsters floorCached openDoors projectileShots magicCasts quickPage dungeonFloorNumber'.split()
Path('build/terrain-symbols.h').write_text('\n'.join('#define S_'+n+' 0x'+sym[n] for n in names))
Path('build/perf-symbols.h').write_text('#define P_profileCycles 0x'+sym['profileCycles'] if 'profileCycles' in sym else '')
subprocess.run(['cc','-O2',*shlex.split(os.environ.get('MGBA_CFLAGS','')),'performance_capture.c',*shlex.split(os.environ.get('MGBA_LIBS','-lmgba')),'-o','build/perf-bench'],check=True)
output=subprocess.check_output(['build/perf-bench','Diablo-Quarter-v0.93-'+label+'.gba'],text=True);print(output);Path('build/'+label+'-views.txt').write_text(output)
for p in Path('build').glob('terrain-*.ppm'):p.rename(p.with_name(label+'-'+p.name))
