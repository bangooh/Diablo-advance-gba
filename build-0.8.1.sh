#!/usr/bin/env bash
set -euo pipefail
unset PYTHONOPTIMIZE
export PYTHONDONTWRITEBYTECODE=1
root=$(cd "$(dirname "$0")" && pwd)
if [ "$#" != 2 ] && { [ "$#" != 4 ] || [ "$3" != "--verified-base" ]; }; then echo "Usage: bash build-0.8.1.sh MPQ OUT [--verified-base R82]" >&2; exit 2; fi
mpq=$(realpath "$1")
out=$(realpath -m "$2")
case "$out/" in "$root/"*) echo "Use an output directory outside this checkout" >&2; exit 2;; esac
mkdir "$out"
cp -R "$root/updates" "$out/work"
if [ "$#" -eq 2 ];then
 python3 -B "$root/recovery/from_mpq.py" "$mpq" "$out/base" --r82
 base="$out/base/Diablo-Advance-R82.gba"
else
 test "$3" = --verified-base
 base=$(realpath "$4")
fi
if [ -n "${ARM14_BIN:-}" ]; then export PATH="$ARM14_BIN:$PATH";fi
cd "$out/work"
(cd 83;ln -s "$base" Diablo-Advance-R82.gba;python3 build.py)
(cd 84;bash build ../83/R83-P1235.gba;python3 ../fix84.py;sha256sum -c hashes)
(cd 85;python3 patch.py ../84/game.gba)
for t in 86 87 97 112;do
 (cd "$t"
 case "$t" in 86) n=85;;87) n=86;;97) n=87;;*) n=97;;esac
 ln -s "../$n/game.gba" "R$n.gba"
 if [ "$t" = 97 ];then ln -s "$mpq" DIABDAT.MPQ;python3 pack.py;fi
 if [ "$t" = 112 ];then bash cc;else bash build;fi)
done
sha256sum -c sha256
(cd 113;bash build ../112/game.gba)
cp -r 112/rfu 114/
(cd 114;bash build ../113/game.gba)
python3 - <<'PY'
from pathlib import Path
import hashlib
rom=Path("114/game.gba").read_bytes()
assert rom.count(b'V0.8.1 R82') == 1
rom=rom.replace(b'V0.8.1 R82', b'0.8.1 R114')
assert hashlib.sha256(rom).hexdigest()=='3b035556d69c359f324d5b7e14316ccc5cb7280276bbddfe9a41e80684589b6c'
Path("../Diablo-Advance-0.8.1.gba").write_bytes(rom)
PY
sha256sum ../Diablo-Advance-0.8.1.gba
