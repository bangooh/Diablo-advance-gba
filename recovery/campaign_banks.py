"""Rebuild campaign inputs using MPQ art and the checked-in conversion recipes."""
import argparse
import json
import shutil
import subprocess
import sys
import tempfile
from itertools import accumulate
from pathlib import Path

from restore import HERE, check, verify_mpq, verify_list
ROOT = HERE.parent
RECIPES = HERE / 'recipes'
TOOLS = 'tools/campaign/'
BANKS = ('monster', 'ranged', 'magic')
# Source frame, other already planted frame, crop and contact point for each facing.
FEET = [
    (2, 6, [48,77,69,84], [65,83]), (0, None, [54,78,64,85], [57,84]),
    (0, None, [46,76,66,83], [52,82]), (0, None, [44,73,70,80], [51,79]),
    (0, None, [48,75,69,82], [62,81]), (1, 7, [52,76,66,83], [59,82]),
    (1, 7, [49,76,60,83], [57,82]), (0, None, [48,74,72,81], [53,80]),
]

def prepare(root, mpq):
    for name in ('build/caster-compare','campaign','tools/campaign'):
        (root/name).mkdir(parents=True)
    for name in ('', 'tools/campaign', 'campaign'):
        for f in (ROOT/'native'/name).iterdir():
            if f.suffix in ('.py','.c','.h','.s') and f.is_file():
                shutil.copyfile(f, root/name/f.name)
    for f in (ROOT/'builder/codec').iterdir():
        if f.is_file():
            shutil.copyfile(f, root/'tools'/f.name)
    shutil.copytree(ROOT/'builder/codec/vendor', root/'tools/vendor')
    for f in RECIPES.glob('*priority.json'):
        shutil.copyfile(f, root/TOOLS/f.name)
    shutil.copyfile(RECIPES/'roster.json', root/'roster.json')
    shutil.copyfile(HERE/'renderer/palette.h', root/'assets.h')
    sys.path.insert(0, str(ROOT/'native/tools/campaign'))
    import pose_codec, mpyq
    from mpq_read import read_mpq
    (root/'campaign/pose_table.inc').write_text(','.join(map(str,pose_codec.table))+'\n')
    archive = mpyq.MPQArchive(str(mpq), listfile=False)
    try:
        (root/'L1.PAL').write_bytes(read_mpq(archive, r'Levels\L1Data\L1.PAL'))
        for name in ('diab1','diab2a','diab3a','diab4a','diab2b','diab3b','diab4b'):
            path = 'Levels/L4Data/'+name+'.DUN'
            dest = root/'campaign-assets'/path
            dest.parent.mkdir(parents=True, exist_ok=True)
            dest.write_bytes(read_mpq(archive, path.replace('/', chr(92))))
    finally:
        archive.file.close()

def feet(root, pixels=None):
    from build_idle_feet import frames, region
    if pixels is not None:
        table = frames((root/'ranged_assets.h').read_text())
    patches = []
    for direction, (source, skip, box, foot) in enumerate(FEET):
        first = 224 + direction * 8
        def crop(index):
            offset, _, w, h, *_ = table[index]
            return region(pixels[offset:offset+w*h], w, box).hex()
        for i in range(8):
            if i in (source, skip):
                continue
            row = dict(bank='ranged', name=f'SLTAS-d{direction}-f{i}', index=first+i, box=box)
            if pixels is not None:
                row.update(original=crop(first+i), fixed=crop(first+source), fixed_foot=foot)
            patches.append(row)
    (root/'idle-feet-patches.json').write_text(json.dumps(dict(patches=patches)))

def build(root, mpq, output):
    prepare(root, mpq)
    sys.path.insert(0, str(ROOT/'native'))
    from clean_sprite_fringe import FRINGE
    def run(name, *args):
        print('Building', name, flush=True)
        subprocess.run([sys.executable,'-B',name+'.py',*args],cwd=root,check=True)
    def pixels(name):
        return root/(name+'-pixels.bin')
    shutil.copyfile(HERE/'warrior.py', root/'warrior.py')
    run('warrior', mpq, RECIPES/'warrior.json')
    run('source_sprite_audit', mpq, '--bank', 'warrior')
    run('build_armor', mpq)
    with (root/'assets.h').open('a') as header:
        for name,count in [('attack',16),('walk',8),('player',10)]:
            frames = ('{122,99,'+name+f'_{d}_{i},96'+'}' for d in range(8) for i in range(count))
            print('static const Sprite '+name+'[]={'+','.join(frames)+'};',file=header)
    run('build_contacts')
    shutil.copyfile(HERE/'renderer/palette.h', root/'assets.h')
    feet(root)
    for name in BANKS:
        run('build_monsters' if name == 'monster' else 'build_'+name+'_assets', mpq)
    raw = {name:pixels(name).read_bytes() for name in BANKS}
    feet(root, raw['ranged'])
    run('build_idle_feet')
    run('fix_source_rogue_edges', mpq)
    run('clean_sprite_fringe', '--actors-only')
    for name in ('ranged','monster'):
        run('source_sprite_audit', mpq, '--bank', name)
    run('source_sprite_audit', mpq, '--magic-only')
    run('clean_sprite_fringe', '--magic-only')
    # Delta-coded positions select source colours to retain or remap. No pixel payloads.
    masks = json.loads((RECIPES/'edges.json').read_text())
    for name in BANKS:
        data = bytearray(pixels(name).read_bytes())
        for i in accumulate(masks[name]):
            data[i] = FRINGE[raw[name][i]]
        if name == 'magic':
            for i in accumulate(masks['restore']):
                data[i] = raw[name][i]
        pixels(name).write_bytes(data)
    check(pixels('monster'),'01db8ecc7c7c44fd166c76418974e9e953f42ca6787313aac74c90005b4518ac')
    run('build_fireflight')
    run(TOOLS+'build_monster_bank', mpq)
    run(TOOLS+'compact_monster_palette','--apply')
    for tool in ('reduce_monster_frames','pack_fast_frames','retier_combat_frames',
                 'scale_large_monsters','pack_monster_strips','pack_monster_bounds',
                 'pack_direct_rows','pack_caster_hot_frame','compress_shared_art','fast_magic_frames'):
        run(TOOLS+tool)
    run(TOOLS+'fast_magic_frames','--bank','ranged')
    for tool in ('pack_magic_rows','pack_native16_hot','pack_latency_frames','pack_boss_frames'):
        run(TOOLS+tool)
    expected = {n:h for h,n in (s.split() for s in (HERE/'private-inputs.sha256').read_text().splitlines())}
    for name in BANKS + ('armor',):
        path = 'campaign/'+name+'-pixels.bin'
        check(root/path, expected[path])
    shutil.copyfile(HERE/'renderer/shades.h', root/'shades.h')
    shutil.copyfile(HERE/'combat.py', root/'combat.py')
    run(TOOLS+'build_roster')
    run(TOOLS+'import_unique_colors', mpq)
    run(TOOLS+'build_spitter_art', mpq)
    run('combat')
    verify_list(root, 'combat.sha256')
    output.mkdir()
    files = [line.split()[1] for line in (HERE/'combat.sha256').read_text().splitlines()]
    for path in files + [f'campaign/{n}-pixels.bin' for n in BANKS + ('armor',)]:
        (output/path).parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(root/path, output/path)

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('mpq', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    out = args.output.resolve()
    if not __debug__ or out.exists() or ROOT in out.parents:
        parser.error('Use a new directory outside the checkout and normal Python.')
    mpq = args.mpq.resolve(strict=True)
    verify_mpq(mpq)
    out.parent.mkdir(exist_ok=True, parents=True)
    with tempfile.TemporaryDirectory(dir=out.parent) as tmp:
        work = Path(tmp)
        build(work, mpq, work/'result')
        (work/'result').rename(out)
