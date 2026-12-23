"""Rebuild and check the original Sight ancestor of Quarter R78."""
import sys, shutil, subprocess, hashlib, re, os, argparse
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE/'codec'))
from editions import verify_mpq
import art, mpyq
from mpq_read import read_mpq

SIGHT = 'f39523564d5e476609325e037b5fa2f154d22ad51c2d5d41cf2e7b62eaa22551'
R78 = '07fbc5dc5b4282ec693f0db71909eb6521dd61c90cabf5fec802224cb282ff6a'
FLAGS = '-DCAMERA_UPRIGHT_WALLS=1 -DCPU_WALL_COLUMNS=1 -DTALL_DUNGEON_WALLS=1 -DCAMERA_OCCLUSION_HIDE=1'
def check(path, expected):
    digest = hashlib.sha256(path.read_bytes()).hexdigest()
    if digest != expected:
        raise ValueError(f'{path.name}: expected {expected}, got {digest}')
    print('PASS',path.name,digest,flush=True)

def assets(root, mpq):
    arc = mpyq.MPQArchive(str(mpq),listfile=False)
    try:
        for level in (2,3,4):
            for suffix in ('.CEL','.MIN','.SOL','.TIL','_1.PAL'):
                name = f'Levels/L{level}Data/L{level}{suffix}'
                dest = root/'campaign-assets'/name
                dest.parent.mkdir(exist_ok=True,parents=True)
                dest.write_bytes(read_mpq(arc,name.replace('/',chr(92))))
        palette = re.search(r'palette\[.*?\]\s*=\s*\{([^}]+)',(root/'assets.h').read_text())[1]
        (root/'fireflight-pixels.bin').write_bytes(art.fire(arc,list(map(int,palette.split(',')))[:168]))
    finally:
        arc.file.close()
    (root/'build/campaign16').mkdir(exist_ok=True,parents=True)
    for tool in ('build_terrain_tables','build_region_art','cache_raw_walls'):
        subprocess.run([sys.executable,'tools/campaign/'+tool+'.py'],cwd=root,check=True)

def verify_list(root,filename):
    for line in (HERE/filename).read_text().splitlines():
        digest, name = line.split()
        check(root/name,digest)

def build(source, mpq, root):
    verify_mpq(mpq)
    root.mkdir(parents=True,exist_ok=False)
    ignore = shutil.ignore_patterns('*.gba','*.sav','*.elf','*.o','*.mpq','*.MPQ','__pycache__','.git','region-walls.bin','region_art.h','terrain_tables.inc','region_bank.s')
    for name in ('tools','reference','campaign'):
        shutil.copytree(source/name,root/name,ignore=ignore)
    for file in source.iterdir():
        if file.suffix in {'.py','.c','.inc','.h','.ld','.s','.bin'} and file.name!='fireflight-pixels.bin' and file.is_file():
            shutil.copyfile(file,root/file.name)
    for file in (HERE/'units').iterdir():
        if file.is_file():
            shutil.copyfile(file,root/file.name)
    with (HERE/'native.patch').open('rb') as diff:
        subprocess.run(['patch','-R','-p1'],cwd=root,stdin=diff,check=True)
    verify_list(root,'baseline.sha256')
    assets(root,mpq)
    verify_list(root,'assets.sha256')
    env = dict(os.environ, EXTRA_CFLAGS=FLAGS, PYTHONPATH=os.pathsep.join(map(str,[root/'tools',HERE/'codec',root])),
               ZIG_LOCAL_CACHE_DIR=str(root/'.local'),ZIG_GLOBAL_CACHE_DIR=str(root/'.global'))
    subprocess.run([sys.executable,'build_perf.py','sight','--hw-floor','--campaign-native'],env=env,cwd=root,check=True)
    check(root/'Diablo-Quarter-v0.93-sight.gba',SIGHT)
    print('Sight prerequisite verified. R78 has not been built.')

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source',type=Path)
    parser.add_argument('mpq',type=Path)
    parser.add_argument('new_workdir',type=Path)
    a = parser.parse_args()
    build(a.source.resolve(),a.mpq.resolve(),a.new_workdir.resolve())
