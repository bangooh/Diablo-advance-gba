"""Apply the 0.8.1 source revisions to this build's verified Wounded output."""
from pathlib import Path
import os
import re
import shutil
import struct
import subprocess
import sys
from audio_stages import HISTORY, HERE, check


def run(d, script, *args):
    subprocess.run([sys.executable, '-B', script, *args], cwd=d, check=True, env=dict(os.environ, PYTHONPATH=os.pathsep.join([str(d),str(HERE),os.environ.get('PYTHONPATH','')])))


def performance(root, audio, wounded, mpq):
    d = root/'p2'
    shutil.copytree(HISTORY/'Quarter-P2-Source-QA',d)
    for name in ['speech.h','prior/p0/speech.h','prior/v081/tracks.h']:
        shutil.copyfile(audio/'r7/tracks.h',d/name)
    shutil.copyfile(audio/'r3/tracks.h',d/'prior/p0/tracks.h')
    run(d,'rebuild.py',wounded,mpq)
    previous, = d.glob('*.gba')
    return previous


def revisions(root, previous, mpq):
    for i in (1,2,3,5,6,7,8):
        name = {1:'P3',2:'P3-R2'}.get(i, f'R{i}')
        source = HISTORY/f'Quarter-{name}-Source-QA'
        d = root/f'rev{i}'
        shutil.copytree(source/{5:'trial',6:'r6'}.get(i,'.'),d)
        # R5 superseded R4 and starts directly from R3. R8 samples the R6 wells.
        args = [previous] if i != 8 else [r6, previous]
        run(d,'build.py',*args)
        previous, = d.glob('*.gba')
        if i == 6:
            r6 = previous
    check(previous,'56a215583dff977a2454a070c2449ddab683f5bd3ee23c7d5044d87961565ccd')
    d = root/'stairs'
    shutil.copytree(HISTORY/'Quarter-R10-Source-QA',d)
    shutil.copytree(HISTORY/'Quarter-R9-Source-QA',d,dirs_exist_ok=True)
    (d/'data').mkdir()
    (d/'data/DIABDAT.MPQ').symlink_to(mpq)
    shutil.copyfile(previous,d/'base.gba')
    # The stair quantizer explicitly restricts indices to the first 168 entries.
    header = (HERE/'renderer/campaign.h').read_text()
    values = re.search(r'palette\[256\]=\{([^}]+)',header)[1].strip(',').split(',')
    (d/'palette.bin').write_bytes(struct.pack('<168H',*map(int,values)).ljust(512,b'\0'))
    subprocess.run(['cc','-shared','-fPIC','-O2','-Iblast','blastwrap.c','blast/blast.c','-o','blast.so'],cwd=d,check=True)
    run(d,'original.py',*(r'levels\l1data\l1.'+ext for ext in ('cel','min','til','pal')))
    run(d,'stairs.py')
    r9, = d.glob('*-R9.gba')
    check(r9,'d3582a87dbe26d05858d15d07cfe93b5fc9bebdb020f4ffcc92c08144066add1')
    shutil.copyfile(r9,d/'base.gba')
    run(d,'build.py')
    r10, = d.glob('*-R10.gba')
    check(r10,'35a150e29708e287d2fc475f52b2ef3f9e16edd8199846152e8e410e660f40a1')
    return r10


def dungeons(root, r10, mpq):
    previous = r10
    for i in [14,15,16,17,18,21]:
        d = root/f'rev{i}'
        src = HISTORY/f'Quarter-R{i}-Source-QA'
        shutil.copytree(src/'r17' if i==17 else src,d)
        shutil.copyfile(previous,d/'base.gba')
        shutil.copyfile(r10.parent/'palette.bin',d/'palette.bin')
        if i in (14,16,18,21):
            (d/'data').mkdir(exist_ok=True)
            (d/'data/DIABDAT.MPQ').symlink_to(mpq)
            subprocess.run(['cc','-shared','-fPIC','-O2','-Iblast','blastwrap.c','blast/blast.c','-o','blast.so'],cwd=d,check=True)
        if i==18:
            (d/'qa').mkdir(exist_ok=True)
            run(d,'original.py',*(r'levels\l3data\l3'+ext for ext in ('.min','.til','.cel','.pal','pfoul.pal','pwater.pal')))
            run(d,'atlas.py')
            run(d,'patch.py')
        elif i==21:
            (d/'qa').mkdir(exist_ok=True)
            shutil.copyfile(previous,d/'qa/R18.gba')
            shutil.copyfile(d/'palette.bin',d/'r21/palette.bin')
            run(d,'r21/build.py')
        else:
            run(d,'build.py')
        previous, = d.rglob(f'*-R{i}.gba')
        print('Finished',previous.name,flush=True)
    check(previous,'5846b1ff195a4745d418ef8152a8e09b6793397b83a3ab7ed04c49f770204683')
    return previous


def graphics(root, previous, mpq):
    palette = previous.parent/'palette.bin'
    for i in range(22,33):
        name = {28:'Graphics-QA',32:'Test-QA'}.get(i,'Source-QA')
        source = HISTORY/f'Quarter-R{i}-{name}'
        d = root/f'rev{i}'
        sub = {27:'p27',29:'q29',32:'qa32'}.get(i, f'r{i}')
        if i in (31,32):
            source = source/sub
        shutil.copytree(source,d)
        if i in (22,23):
            (d/'data').mkdir()
            (d/'data/DIABDAT.MPQ').symlink_to(mpq)
            shutil.copyfile(palette,d/sub/'palette.bin')
            (d/f'r{i-1}').mkdir(exist_ok=True)
            shutil.copyfile(previous,d/f'r{i-1}'/previous.name)
            subprocess.run(['cc','-shared','-fPIC','-O2','-Iblast','blastwrap.c','blast/blast.c','-o','blast.so'],cwd=d,check=True)
            run(d,sub+('/make.py' if i==22 else '/build.py'))
            previous, = (d/sub).glob('*.gba')
        else:
            shutil.copyfile(previous,d/('base.gba' if i==24 else f'r{i-1}.gba'))
            if i in (30,31):
                lib = d/'gfx' if i==30 else d
                subprocess.run(['cc','-O3','-shared','-fPIC','decode.c','-o','dec.so'],cwd=lib,check=True)
            if i==31:
                shutil.copyfile(palette,d/'palette.bin')
                subprocess.run(['c++','-std=c++17','-O3','-shared','-fPIC','lz.cpp','-o','lz.so'],cwd=d,check=True)
            run(d,'build.py' if i in (28,30,31,32) else sub+'/build.py',*(['r30.gba'] if i==31 else []))
            previous = d/('r32test.gba' if i==32 else f'r{i}.gba')
        print('Finished',previous.name,flush=True)
    return previous
