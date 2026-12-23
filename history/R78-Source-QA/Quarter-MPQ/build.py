"""Rebuild the MPQ-backed R78 banks and link the ARM overlay."""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile

import build77, build78
import sound
import art
from engine.assemble import apply

ROOT = Path(__file__).resolve().parent
ARCHIVE = '6bc120a603fdb383ff91f374e7db599765d6230d81e5a4c1b33f8254911774e7'
BASE = '6568553d5e39c46bce0356822880cc5b7826175b0032cc67b33a7b5dd228d45f'
TARGET = '07fbc5dc5b4282ec693f0db71909eb6521dd61c90cabf5fec802224cb282ff6a'
SIZE = 32 * 1024 * 1024
FIRE = (22290056,351988)
LEVELS = [(2,497792,1280,499072,559),(3,499632,1248,500880,560),(4,501440,1096,502536,456)]

def verify_file(path, size, expected):
    if path.stat().st_size != size:
        raise ValueError(f'Unexpected size for {path.name}, expected {size} bytes')
    digest = hashlib.sha256()
    with path.open('rb') as f:
        for chunk in iter(lambda: f.read(1024*1024), b''):
            digest.update(chunk)
    if digest.hexdigest() != expected:
        raise ValueError(f'Wrong revision of {path.name}')

def levels():
    for level,a,n,b,m in LEVELS:
        for ext,offset,size in [('TIL',a,n),('SOL',b,m)]:
            yield offset,size,fr'Levels\L{level}Data\L{level}.{ext}'

def regions():
    result = [(offset,length) for offset,length,_ in levels()]
    result.append(FIRE)
    result.extend((pos,n) for pos,mode,name,n,digest in sound.slots())
    last = 0
    for offset,length in sorted(result):
        if offset < last or length <= 0 or offset + length > SIZE:
            raise ValueError('Overlapping or invalid region')
        last = offset + length
    return dict(result)

def regenerate(rom, mpq):
    remaining = regions()
    # Discard every replaced region before reading the MPQ.
    for pos,n in remaining.items():
        rom[pos:pos+n] = bytes(n)
    def insert(pos, data):
        if remaining.pop(pos) != len(data):
            raise ValueError(f'Unexpected bank size at {pos:#x}')
        rom[pos:pos+len(data)] = data
    archive = sound.mpyq.MPQArchive(str(mpq),listfile=False)
    try:
        for pos,n,name in levels():
            insert(pos,sound.read_mpq(archive,name))
        insert(FIRE[0],art.fire(archive,struct.unpack_from('<168H',rom,585936)))
    finally:
        archive.file.close()
    print('Rebuilt 6 terrain tables and 224 firebolt frames.',flush=True)
    for pos,pcm in sound.generate(mpq):
        insert(pos,pcm)
    if remaining or hashlib.sha256(rom).hexdigest()!=BASE:
        raise ValueError('Reconstructed input does not match R75')
    print('Verified all 149 audio slots and R75 image.',flush=True)

def assemble(rom):
    old = Path.cwd()
    with tempfile.TemporaryDirectory() as tmp:
        for item in ['direct.s','direct.ld']:
            shutil.copyfile(ROOT/'engine'/item, Path(tmp)/item)
        try:
            os.chdir(tmp)
            apply(rom)
        finally:
            os.chdir(old)
    build77.patch(rom)
    build78.patch(rom)
    if len(rom)!=SIZE or hashlib.sha256(rom).hexdigest()!=TARGET:
        raise ValueError('R78 verification failed')

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('mpq',type=Path)
    parser.add_argument('--base',required=True,type=Path,help='Private R75 reference image')
    parser.add_argument('--output','-o',type=Path,help='New output file outside the source tree. Omit for verification only.')
    args=parser.parse_args()
    if args.output:
        dest=args.output.resolve()
        if dest.suffix.lower()!='.gba' or ROOT in dest.parents or dest.exists() or args.output.is_symlink():
            raise ValueError('Use a new .gba path outside the source tree')
    if sys.byteorder!='little':
        raise ValueError('Little-endian host required')
    for exe in ['ffmpeg',os.getenv('CC','cc')]+['arm-none-eabi-'+x for x in ['as','ld','objcopy','nm']]:
        if not shutil.which(exe):
            raise ValueError(f'Missing tool {exe}')
    verify_file(args.mpq,517501242,ARCHIVE)
    verify_file(args.base,SIZE,BASE)
    rom=bytearray(args.base.read_bytes())
    regenerate(rom,args.mpq)
    assemble(rom)
    print('R78 SHA-256',TARGET)
    if args.output:
        with dest.open('xb') as f:
            f.write(rom)
        verify_file(dest,SIZE,TARGET)

if __name__=='__main__':
    try:
        main()
    except (ValueError,OSError,subprocess.CalledProcessError) as exc:
        sys.exit(f'Build failed. {exc}')
