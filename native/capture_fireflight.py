from pathlib import Path
import subprocess,json,hashlib
R=Path(__file__).resolve().parent;NM='/Applications/ArmGNUToolchain/15.3.rel1/arm-none-eabi/bin/arm-none-eabi-nm'
names='px pz fx fz yaw heading playerClass playerHealth attackTime attackActive attackHit prevKeys floorCached enemies projectiles projectileShots renderFrames'.split()
lines=['typedef struct {'+''.join('unsigned '+n+';' for n in names)+'} Symbols;']
for version,name in [(33,'oldSymbols'),(34,'newSymbols')]:
 base=R if version==34 else R.parent/'quarter-rom-v033';raw=subprocess.check_output([NM,'-n',str(base/'demo.elf')],text=True);syms={f[2]:int(f[0],16) for l in raw.splitlines() if len(f:=l.split())==3}
 lines.append('static const Symbols '+name+'={'+','.join(hex(syms[n]) for n in names)+'};')
(R/'build/fireflight-symbols.h').write_text('\n'.join(lines)+'\n')
subprocess.run(['clang','-O2','-I/tmp/mgba-0.10.5/include','-I/tmp/mgba-build/include','fireflight_emulator_test.c','-L/tmp/mgba-build','-lmgba','-Wl,-rpath,/tmp/mgba-build','-o','build/fireflight-emulator-test'],cwd=R,check=True)
for version in [33,34]:
 p=subprocess.run(['build/fireflight-emulator-test',str(version)],cwd=R,capture_output=True,text=True);(R/f'build/fireflight-v{version}.log').write_text(p.stdout+p.stderr);print(p.stdout+p.stderr,flush=True);p.check_returncode()
