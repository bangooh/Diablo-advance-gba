#!/bin/sh
set -eu
P=${PYTHON:-python3}
cc -shared -O2 -fPIC r42/fast_decode.c -o r42/decoder.so
"$P" r42/pack.py
"$P" r42/strips.py
"$P" r42/build.py
shasum -a 256 r42/test42.gba
