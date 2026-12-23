"""Exercise the MPQ readers and sound conversion without a base ROM."""
from pathlib import Path
import sys
import argparse
from build import sound, art, levels, verify_mpq

def validate(path):
    edition = verify_mpq(path)
    archive = sound.mpyq.MPQArchive(str(path), listfile=False)
    try:
        for _, length, name in levels():
            if len(sound.read_mpq(archive,name)) != length:
                raise ValueError('Unexpected table: '+name)
        if len(sound.read_mpq(archive,r'Levels\L1Data\L1_1.PAL')) != 768:
            raise ValueError('Invalid L1 palette')
        for direction in range(1,17):
            raw = sound.read_mpq(archive,fr'Missiles\Fireba{direction}.CL2')
            if sum(1 for _ in art.frames(raw)) != 14:
                raise ValueError('Invalid animation direction '+str(direction))
    finally:
        archive.file.close()
    if sum(1 for _ in sound.generate(path)) != 149:
        raise ValueError('Audio slot count mismatch')
    print(edition, 'PASS: 6 terrain tables, 224 decoded frames, 149 verified sound slots. No ROM written.')

if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('mpq',type=Path)
    try:
        validate(p.parse_args().mpq)
    except (ValueError,OSError) as err:
        sys.exit(str(err))
