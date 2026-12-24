"""Link a fresh, private Sight prerequisite after the generated headers pass QA."""
import os
import shutil
import subprocess
import sys
from restore import HERE, SIGHT, FLAGS, check, verify_list

def link(stage, root):
    shutil.copytree(HERE.parent/'native',root,ignore=shutil.ignore_patterns('__pycache__','build'))
    shutil.copytree(stage,root,dirs_exist_ok=True)
    shutil.copytree(HERE/'units',root,dirs_exist_ok=True)
    with (HERE/'native.patch').open('rb') as changes:
        subprocess.run(['patch','-R','-p1'],cwd=root,stdin=changes,check=True)
    verify_list(root,'baseline.sha256')
    verify_list(root,'assets.sha256')
    # Software-only tables are dead in the hardware campaign configuration.
    main = root/'main.c'
    main.write_text(main.read_text().replace('#include "sprite_bounds.h"',''))
    floor = root/'floor.inc'
    floor.write_text(floor.read_text().replace('#include "floor_assets.h"','').replace(
        '#include "terrain_assets.h"',
        'extern const u8 specialFloor[34][16][1024];extern const u8 wallTextures[2][1024];'))
    # The campaign pass already built these banks and validated their hashes.
    build = root/'build_perf.py'
    script = build.read_text()
    start = script.index(' build_combat_rows(R,')
    end = script.index(' build_uniques(R)',start)+len(' build_uniques(R)')
    build.write_text(script[:start]+script[end:])
    env = dict(os.environ, EXTRA_CFLAGS=FLAGS, ZIG_LOCAL_CACHE_DIR=str(root/'.local'),
               ZIG_GLOBAL_CACHE_DIR=str(root/'.global'))
    subprocess.run([sys.executable,'build_perf.py','sight','--hw-floor','--campaign-native'],
                   cwd=root,env=env,check=True)
    rom = root/'Diablo-Quarter-v0.93-sight.gba'
    check(rom,SIGHT)
    rom.rename(stage/'Sight.gba')
    shutil.copyfile(root/'build/sight-symbols.txt',stage/'sight-symbols.txt')
