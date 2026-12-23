from pathlib import Path
import argparse,json,subprocess
ap=argparse.ArgumentParser();ap.add_argument('--release-only',action='store_true');args=ap.parse_args()
ROOT=Path(__file__).resolve().parent
NM='/Applications/ArmGNUToolchain/15.3.rel1/arm-none-eabi/bin/arm-none-eabi-nm'
base=set('px pz yaw heading playerHealth enemies activeMonsters renderFrames'.split())
for label,elf in ([('release','demo.elf')] if args.release_only else [('release','demo.elf'),('profile','profile.elf')]):
 raw=subprocess.check_output([NM,'-n',str(ROOT/elf)],text=True)
 wanted=base.copy()
 if label=='profile':wanted.update('profileCycles profileCalls profileFrames profileFloorPixels profileFlags'.split())
 elif any(line.endswith(' profileCycles') for line in raw.splitlines()):raise AssertionError('Profiler leaked into release')
 entries=[]
 for line in raw.splitlines():
  f=line.split()
  if len(f)==3 and f[2] in wanted:entries.append('#define S_'+f[2]+' 0x'+f[0]);wanted.remove(f[2])
 assert not wanted,wanted
 (ROOT/'build'/f'symbols-{label}.h').write_text('\n'.join(entries)+'\n')
 cmd=['clang','-O2','-I/tmp/mgba-0.10.5/include','-I/tmp/mgba-build/include','profile_bench.c','-L/tmp/mgba-build','-lmgba','-Wl,-rpath,/tmp/mgba-build','-o',f'build/bench-{label}']
 if label=='profile':cmd.insert(1,'-DMEASURE_PROFILE')
 subprocess.run(cmd,cwd=ROOT,check=True)
 rom='profile.gba' if label=='profile' else 'Diablo-Quarter-v0.33.gba'
 output=subprocess.check_output([f'build/bench-{label}',rom],cwd=ROOT,text=True)
 (ROOT/'build'/f'bench-{label}.jsonl').write_text(output)
 rows=[json.loads(l) for l in output.splitlines()]
 print(label,[(r['scene'],r['fps']) for r in rows],flush=True)
