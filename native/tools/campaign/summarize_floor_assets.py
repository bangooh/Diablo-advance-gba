#!/usr/bin/env python3
"""Measure unique floor frame storage from an observed mGBA roster log.

Usage: python tools/campaign/summarize_floor_assets.py HEADER ROSTERS OUT.csv
Counts native 8bpp rectangles, deduplicating shared source offsets. The log
covers one generated campaign, not every possible seed or future summon.
"""
import csv
import re
import sys
from pathlib import Path


def array(text, name):
    return text.split(name + '[]={', 1)[1].split('};', 1)[0]


def audit(header, roster):
    text = Path(header).read_text()
    frames = [tuple(map(int, m.split(','))) for m in
              re.findall(r'\{([^{}]+)\}', '{' + array(text, 'monsterFrames'))]
    sizes = list(map(int, array(text, 'campaignFrameBytes').split(',')))
    types = []
    for row in array(text, 'monsterTypes').splitlines():
        clips = re.findall(r'\{(\d+),(\d+),(\d+)\}', row)
        assert len(clips) == 6, row
        types.append([tuple(map(int, c)) for c in clips])
    assert len(types) == 97 and len(frames) == len(sizes)
    def measure(kinds, states, directions=8):
        unique = {}
        for k in kinds:
            for state in states:
                first, count, _ = types[k][state]
                for i in range(first, first + count * directions):
                    offset, w, h, *_ = frames[i]
                    unique[offset] = (w*h, sizes[i] & 32767)
        return (len(unique), sum(v[0] for v in unique.values()),
                sum(v[1] for v in unique.values()))
    rows = []
    for floor, seed, roster in re.findall(r'ROSTER floor=(\d+) seed=(\d+) kinds=(.*)', Path(roster).read_text()):
        counts = dict(tuple(map(int, p.split(':'))) for p in roster.strip(',').split(','))
        all_frames, raw, compressed = measure(counts, range(6))
        active = measure(counts, range(3))[1]
        one_dir = measure(counts, range(3), 1)[1]
        rows.append(dict(floor=int(floor), seed=int(seed), kinds=len(counts), actors=sum(counts.values()),
                         unique_frames=all_frames, raw_bytes=raw, compressed_bytes=compressed,
                         stand_walk_attack_bytes=active, one_direction_active_bytes=one_dir))
    assert [r['floor'] for r in rows] == list(range(1,17))
    return rows


if __name__ == '__main__':
    rows = audit(sys.argv[1], sys.argv[2])
    with open(sys.argv[3], 'w') as f:
        writer = csv.DictWriter(f, rows[0].keys()); writer.writeheader(); writer.writerows(rows)
    for row in rows:
        print(f"F{row['floor']:02d}: {row['kinds']} kinds, {row['raw_bytes']/1048576:.2f} MiB raw, "
              f"{row['compressed_bytes']/1024:.1f} KiB compressed, "
              f"{row['one_direction_active_bytes']/1024:.1f} KiB active/one direction")
