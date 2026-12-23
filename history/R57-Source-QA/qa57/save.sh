set -e
export SAVE=sample57.sav
r=QR57Info.gba
./sim $r 160 12:8 40 14:1 40 14:1 60 16:0 40 14:1 45 14:1 100 160 @fresh b203fb80=44 14:8 20 16:40 40 12:1 180 500 >/dev/null 2>save.log
./sim $r 160 12:8 40 14:1 40 14:1 100 14:1 650 @loaded >/dev/null 2>load.log
for f in fresh loaded;do od -j $((0x3fb80)) -N8 -tx4 $f;done
tail -3 load.log
