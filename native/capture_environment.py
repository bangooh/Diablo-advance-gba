"""Capture reconstructed stairs and native animated flames from the GBA ROM."""
from pathlib import Path
import os, shlex, shutil, subprocess
R = Path(__file__).resolve().parent
nm = os.environ.get('ARM_NM') or shutil.which('arm-none-eabi-nm')
if not nm:
    raise SystemExit('Set ARM_NM to arm-none-eabi-nm')
names = set('px pz fx fz yaw heading enemies playerClass playerHealth renderFrames activeMonsters floorCached openDoors projectileShots magicCasts quickPage dungeonFloorNumber'.split())
lines = []
for row in subprocess.check_output([nm, '-n', 'demo.elf'], cwd=R, text=True).splitlines():
    fields = row.split()
    if len(fields) == 3 and fields[2] in names:
        lines.append('#define S_' + fields[2] + ' 0x' + fields[0])
        names.remove(fields[2])
assert not names, names
(R / 'build/terrain-symbols.h').write_text('\n'.join(lines) + '\n')
cc = os.environ.get('CC', 'cc')
cflags = shlex.split(os.environ.get('MGBA_CFLAGS', ''))
libs = shlex.split(os.environ.get('MGBA_LIBS', '-lmgba'))
subprocess.run([cc, '-O2', *cflags, 'environment_emulator_test.c', *libs,
                '-o', 'build/environment-emulator-test'], cwd=R, check=True)
subprocess.run(['build/environment-emulator-test'], cwd=R, check=True)
