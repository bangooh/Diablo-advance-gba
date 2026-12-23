#!/bin/sh
set -eu
gcc -shared -fPIC -O2 -I blast blastwrap.c blast/blast.c -o blast.so
PYTHONPATH=. python3 r21/build.py
echo '5846b1ff195a4745d418ef8152a8e09b6793397b83a3ab7ed04c49f770204683  r21/Diablo-Quarter-v0.8.1-P3-R21.gba' | sha256sum -c -
