"""Recreate verified native terrain, missile and audio inputs in a private folder."""
import argparse
from pathlib import Path
import shutil
import sys
import tempfile
from restore import HERE, assets, verify_list, verify_mpq
ROOT = HERE.parent
sys.path.insert(0, str(ROOT/'builder'))
import sound

def export(mpq, destination):
    mpq = mpq.resolve(strict=True)
    destination = destination.resolve()
    if destination.exists() or ROOT in destination.parents:
        raise ValueError('Choose a new directory outside the checkout')
    verify_mpq(mpq)
    destination.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(dir=destination.parent) as work:
        root = Path(work)/'inputs'
        tools = root/'tools/campaign'
        tools.mkdir(parents=True)
        (root/'campaign').mkdir()
        for script in ['build_terrain_tables.py','build_region_art.py','cache_raw_walls.py']:
            shutil.copyfile(ROOT/'native/tools/campaign'/script, tools/script)
        shutil.copyfile(ROOT/'native/extract_assets.py',root/'extract_assets.py')
        shutil.copyfile(HERE/'renderer/palette.h',root/'assets.h')
        shutil.copyfile(HERE/'renderer/shades.h',root/'shades.h')
        assets(root,mpq)
        verify_list(root,'assets.sha256')
        audio = root/'audio'
        audio.mkdir()
        for offset, data in sound.generate(mpq):
            (audio/f'{offset:08x}.bin').write_bytes(data)
        if len(list(audio.glob('*.bin'))) != 149:
            raise ValueError('Incomplete sound bank')
        private = Path(work)/'verified'
        private.mkdir()
        for name in ['campaign','fireflight-pixels.bin','audio']:
            (root/name).rename(private/name)
        destination.mkdir()
        try:
            for item in private.iterdir():
                item.rename(destination/item.name)
        except Exception:
            for item in ('campaign','fireflight-pixels.bin','audio'):
                if not (private/item).exists() and (destination/item).exists():
                    (destination/item).rename(private/item)
            destination.rmdir()
            raise
    print('Verified native inputs written to',destination)

if __name__ == '__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('mpq',type=Path)
    parser.add_argument('destination',type=Path)
    args=parser.parse_args()
    export(args.mpq,args.destination)
