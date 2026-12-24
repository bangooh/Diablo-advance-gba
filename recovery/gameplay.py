"""Build each revision from freshly produced predecessors in the private scratch tree."""
import os
import shutil
import subprocess
import sys
import re
from performance import HISTORY, HERE, check


def build(root, initial, stage, mpq, *, through_51=False):
    check(initial,'888ea685e78c3a4bf7ff12a957d0980195e192f28136c7ed1e992fa378caae7e')
    root.mkdir()
    native = root/'diablo-quarter-gba-campaign-completion'
    shutil.copytree(HERE.parent/'native',native,ignore=shutil.ignore_patterns('build','__pycache__'))
    (native/'build').mkdir()
    shutil.copyfile(stage/'campaign/pose_table.inc',native/'campaign/pose_table.inc')
    shutil.copytree(HERE/'codec', native/'tools', dirs_exist_ok=True)
    d=root/'revisions'
    d.mkdir()
    env=dict(os.environ, MPQ=str(mpq),PYTHONPATH=os.pathsep.join([str(HERE/'codec'),str(native),os.environ.get('PYTHONPATH','')]),
             ZIG_LOCAL_CACHE_DIR=str(root/'local'),ZIG_GLOBAL_CACHE_DIR=str(root/'global'))
    def call(*args):
        subprocess.run(args,cwd=d,env=env,check=True)
    def run(*args):
        call(sys.executable,'-B',*args)
    def copy(i):
        src,=HISTORY.glob(f'Quarter-R{i}-*QA')
        shutil.copytree(src/f'r{i}',d/f'r{i}')
        for p in (d/f'r{i}').glob('*.py'):
            s=p.read_text().replace("Path.home()/'Downloads/DIABDAT.MPQ'","__import__('os').environ['MPQ']")
            s=s.replace("'/tmp/quarter-zig-cache'","os.environ['ZIG_GLOBAL_CACHE_DIR']").replace("'/tmp/quarter-zig-local'","os.environ['ZIG_LOCAL_CACHE_DIR']")
            s=s.replace("['xcrun','nm',","['arm-none-eabi-nm',")
            p.write_text(s)
    def town_cells():
        # Compile the native initializer against the regenerated town headers.
        source=(native/'dungeon_generation.inc').read_text()
        body=source[source.index('  /* Cleared-town trial:'):source.index('  dungeonCells=runtimeCells;dungeonPieces=townPieces;')]
        host=d/'map.c'
        host.write_text('''#include <stdio.h>
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
#include "town_assets.h"
#include "town_collision.h"
#include "town_layout.inc"
int main(void) {
  u8 runtimeCells[6400];
''' + body + '''
  return fwrite(runtimeCells, 1, 6400, stdout) == 6400 ? 0 : 1;
}
''')
        call('cc','-I',stage/'campaign','-I',native/'campaign','map.c','-o','map')
        return subprocess.check_output([d/'map'],cwd=d)
    shutil.copytree(HISTORY/'Quarter-R33-QA',d/'r33')
    run('-m','ziglang','cc','-target','arm-freestanding-eabi','-mcpu=arm7tdmi','-c','r33/fix.s','-o','r33/fix.o')
    run('-m','ziglang','objcopy','-O','binary','-j','.text','r33/fix.o','r33/fix.bin')
    run('r33/build33.py',initial,'r33.gba')
    (d/'visual').mkdir()
    run(HISTORY/'Quarter-R34-Source-QA/build34.py','r33.gba','visual/b.gba')
    copy(35)
    run('r35/build.py')
    # The released R37 branch originates at R35.
    copy(37)
    call('cc','-O3','-fPIC','-shared',native/'tools/campaign/lz11.c',native/'campaign/fast_decode.c','-o',native/'build/armor-codec.so')
    run('r37/build.py')
    copy(38)
    (d/'r38/cells').write_bytes(town_cells())
    run('r38/build.py')
    copy(40)
    run('r40/build.py')
    copy(41)
    run('r41/build.py','r40/Quarter-R40-Skills-AutoPotion.gba')
    copy(42)
    shutil.copyfile(stage/'campaign/pose_table.inc',d/'r42/pose_table.inc')
    call('cc','-shared','-O2','-fPIC','r42/fast_decode.c','-o','r42/decoder.so')
    for name in ('pack','strips','build'):
        run(f'r42/{name}.py')
    copy(43)
    run('r43/build.py','r42/test42.gba')
    check(d/'r43/Quarter-R43-StableView.gba','0322c5352579c247cfbbdefc49505733cfa5e649e84079c625c90a56ef4ed7cf')
    if not through_51:
        return d/'r43/Quarter-R43-StableView.gba'
    env['DIABDAT']=str(mpq)
    for i in (45,46,47,48):
        copy(i)
        if i==46:
            shutil.copyfile(HERE/'attack-paths.csv',d/'r46/clips.csv')
            shutil.copyfile(stage/'campaign/pose_table.inc',d/'r46/codec/pose_table.inc')
            shutil.copytree(HERE/'codec',d/'r46/codec',dirs_exist_ok=True)
        run(f'r{i}/build.py')
    shutil.copyfile(d/'r48/Quarter-R48-Projection.gba',d/'Quarter-R48-Projection.gba')
    shutil.copytree(HISTORY/'QR49RED6-Source-QA/port',d/'port')
    cmd=(d/'port/make.sh').read_text().replace('python3 patch.py','')
    (d/'port/make.sh').write_text(cmd)
    call('bash','port/make.sh')
    subprocess.run([sys.executable,'-B','patch.py'],cwd=d/'port',env=env,check=True)
    shutil.copyfile(d/'r41/Quarter-R41-NPC-Lamp.gba',d/'Quarter-R41-NPC-Lamp.gba')
    shutil.copytree(HISTORY/'R50-Source-QA',d,dirs_exist_ok=True)
    run('r50.py')
    shutil.copytree(HISTORY/'QR51HQ-Source-QA',d,dirs_exist_ok=True)
    run('build51.py','QR51HQ','b','t','h')
    check(d/'QR51HQ.gba','44dfa4f17f3e29d7d566745efe1ec16481d9ee5c176084680913ee9b4a86487c')
    return d/'QR51HQ.gba'
