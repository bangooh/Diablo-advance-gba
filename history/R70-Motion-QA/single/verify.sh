set -eu
mkdir -p shots
r=../QR70Motion.gba
export SAVE=saved.sav
load(){ ../sim "$r" 160 12:8 40 14:1 40 14:1 100 14:1 650 >/dev/null 2>"$1";tail -3 "$1"; }
load existing
export SAVE=trial.sav
../sim "$r" 160 12:8 40 14:1 40 14:1 60 16:0 40 14:1 45 14:1 100 160 b203fb80=44 14:8 20 16:40 40 12:1 180 500 >/dev/null 2>create
tail -3 create
load reload
od -Ax -tx4 -j $((0x3fb80)) -N8 ew
