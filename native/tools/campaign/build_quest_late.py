"""Verify or refresh the Warlord population in campaign/quest_late.inc.

Reads the open Warlord.DUN, matching the port's late_warlord_* tables.
The closed Warlord2.DUN is a terrain overlay, not a second population.
"""
import argparse
import json
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tools/vendor/mpyq')]
import mpyq
from mpq_read import read_mpq
from native_tables import retail

def tables(mpq):
    data = read_mpq(mpyq.MPQArchive(str(mpq), listfile=False), r'Levels\L4Data\Warlord.DUN')
    words = struct.unpack(f'<{len(data) // 2}H', data)
    w, h = words[:2]
    assert (w, h) == (8, 7)
    n = w * h
    # Check the coordinates against the exact macro layer used in worldgen.
    header = (ROOT / 'reference/campaign16/generated/late_hell.h').read_text()
    packed = header.split('late_warlord[]={', 1)[1].split('};', 1)[0]
    assert data[:4 + 2 * n] == bytes(map(int, packed.split(',')))

    def layer(start):
        cells = words[2 + start*n:2 + (start+4)*n]
        assert len(cells) == 4*n
        return [(i % (2*w), i // (2*w), v) for i, v in enumerate(cells) if v]

    native = retail((ROOT / 'reference/monstdat.cpp').read_text())
    table = native.split('char MonstConvTbl[] = {', 1)[1].split('};', 1)[0]
    kinds = [s.strip() for s in re.sub(r'//[^\n]*', '', table).split(',') if s.strip()]
    enums = (ROOT / 'reference/gameplay/native/enums.h').read_text()
    monsters = enums.split('typedef enum _monster_id {', 1)[1].split('} _monster_id;', 1)[0]
    ids = {k: int(v, 0) for k, v in re.findall(r'(MT_\w+)\s*=\s*(0x[\da-fA-F]+|\d+)', monsters)}
    roster = json.loads((ROOT / 'campaign/monster-catalog.json').read_text())['records']
    assert next(r['kind'] for r in roster if r['native_id'] == ids['MT_BTBLACK']) == 86
    obj = (ROOT / 'reference/gameplay/native/objdat.cpp').read_text()
    obj = obj.split('int ObjTypeConv[] = {', 1)[1].split('};', 1)[0]
    codes = [s.strip() for s in obj.split(',')]
    props = {'OBJ_WARARMOR': 'PROP_WAR_ARMOR', 'OBJ_WARWEAP': 'PROP_WAR_WEAPON'}
    guards, racks = layer(5), layer(9)
    assert len(guards) == 10 and all(kinds[v-1] == 'MT_BTBLACK' for _, _, v in guards)
    assert len(racks) == 6
    positions = ','.join(f'{{{x},{z}}}' for x, z, _ in guards)
    objects = ','.join(f'{{{x},{z},{props[codes[v]]}}}' for x, z, v in racks)
    return (f'static const u8 lateSteelLords[][2]={{{positions}}};\n'
            f'static const u8 lateRacks[][3]={{{objects}}};\n')

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('mpq', type=Path)
    parser.add_argument('--write', action='store_true', help='update the two generated arrays')
    args = parser.parse_args()
    path = ROOT / 'campaign/quest_late.inc'
    start, end = '/* BEGIN Warlord.DUN */\n', '/* END Warlord.DUN */'
    original = path.read_text()
    before, tail = original.split(start)
    _, after = tail.split(end)
    rebuilt = before + start + tables(args.mpq) + end + after
    if args.write:
        path.write_text(rebuilt)
    elif original != rebuilt:
        raise SystemExit('Warlord data mismatch. Regenerate with --write.')
    print('PASS Warlord.DUN macro alignment, 10 Steel Lords and six rack positions/types')
