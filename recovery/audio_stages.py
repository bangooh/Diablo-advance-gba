"""Rebuild historical audio revisions in an empty directory after sight.link."""
import os
import shutil
import subprocess
import sys
from restore import HERE, check, SIGHT

HISTORY = HERE.parent / 'history'
HASHES = [
    SIGHT,
    'baf032c4cd5d526fe200895325b2f3132f49c7fbfe4dae07f0b3265262265b72',
    'd84abc0b0c31a3045f9a3e2c919f137a195b20dadb3964580860d6d02664e1ae',
    '57e2920956cd144c1d6677372a2b9f06a9cda3002a27a6112ed383f7379a672b',
    '61c8f43d2609f5c682d60521ae3797d04eef0fc487b0d8d2f0cba73af9abb52d',
    'd73ce2eee8afba0e35c03788467560a8fea4e4bf015d416184047f148e55f227',
    'a8a2501e1c03d83fe37ebb728c8714944420e00057dcd0765a0e77f5f9979ece',
    '2477e4a41e6693596cf9a07c18c9e09cced8d82b04789385235c6f90e0740695',
]


def build(stage, root, mpq):
    root.mkdir()
    env = dict(os.environ, MPQ=str(mpq))
    env['PYTHONPATH'] = os.pathsep.join(filter(None, [str(HERE/'codec'), env.get('PYTHONPATH')]))

    def run(d, script, *args):
        subprocess.run([sys.executable, '-B', script, *args], cwd=d, env=env, check=True)

    def encoder(d):
        subprocess.run(['c++','-O3','-std=c++17','encode.cpp','-o','encode'], cwd=d, check=True)

    def verify(d, i):
        rom, = d.glob(f'*-R{i}.gba')
        check(rom, HASHES[i])
        print('Verified', rom.name, HASHES[i], flush=True)
        return rom

    def extract(d, script):
        path = d/script
        path.write_text(path.read_text().replace('from extract_assets import', 'from mpq_read import')
                        .replace("os.environ['D']+'/DIABDAT.MPQ'", "os.environ['MPQ']"))
        run(d, script)

    check(stage/'Sight.gba', SIGHT)
    shutil.copyfile(stage/'Sight.gba', root/'Diablo-Quarter-v0.93-Sight.gba')
    shutil.copytree(HISTORY/'Quarter-Audio-R1-Patch', root, dirs_exist_ok=True)
    shutil.copytree(HISTORY/'FullBGM-R3', root/'r3')
    run(root, 'r3/music.py')
    run(root, 'build.py')
    verify(root, 1)
    shutil.copytree(HISTORY/'Quarter-Voice-R2-Patch', root, dirs_exist_ok=True)
    extract(root, 'extract.py')
    run(root, 'r2.py')
    verify(root, 2)
    encoder(root/'r3')
    run(root/'r3','bank.py')
    check(root/'r3/music.bin','da443d192c882d4f4dd70f4461f72c532ff51263cd6c702df96c1127f2b04b35')
    run(root/'r3','build3.py')
    verify(root/'r3',3)
    for i in range(4,8):
        d = root/f'r{i}'
        shutil.copytree(HISTORY/f'Quarter-R{i}-Patch-QA', d)
        if i == 4:
            extract(d,'voices.py')
        if i == 5:
            extract(d,'extract.py')
            encoder(d)
            run(d,'pack.py')
        if i == 6:
            # R6 removes three recordings and relocates the last clip.
            rows = (root/'r5/tracks.h').read_text().splitlines()
            (d/'tracks.h').write_text('\n'.join(rows[:5]+[rows[5].split(',')[0]+','+rows[8].split(',')[1], '};','']))
        if i == 7:
            encoder(d)
            extract(d,'pack.py')
        run(d,'build.py')
        previous = verify(d,i)
    return previous
