#!/bin/sh
set -eu
test -f base.gba
test -f data/DIABDAT.MPQ
gcc -shared -fPIC -O2 -I blast blastwrap.c blast/blast.c -o blast.so
python3 original.py 'levels\l1data\l1.cel' 'levels\l1data\l1.min' 'levels\l1data\l1.til' 'levels\l1data\l1.pal'
python3 stairs.py
