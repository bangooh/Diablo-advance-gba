#!/bin/sh
set -eu
test -f base.gba
test -f data/DIABDAT.MPQ
gcc -shared -fPIC -O2 -I blast blastwrap.c blast/blast.c -o blast.so
python3 build.py
