#!/bin/sh
set -eu
mkdir -p qa data
test -f data/DIABDAT.MPQ
test -f base.gba
gcc -shared -fPIC -O2 -I blast blastwrap.c blast/blast.c -o blast.so
python3 original.py 'levels\l3data\l3.min' 'levels\l3data\l3.cel' 'levels\l3data\l3.til' 'levels\l3data\l3.pal' 'levels\l3data\l3pfoul.pal' 'levels\l3data\l3pwater.pal'
python3 atlas.py
python3 patch.py
