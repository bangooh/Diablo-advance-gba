set -e
export SAVE=legacy57.sav
r=QR56Info.gba
./sim $r 160 12:8 40 14:1 40 14:1 60 16:0 40 14:1 45 14:1 100 160 @oldfresh b203fb80=25 14:8 20 16:40 40 12:1 180 500 >/dev/null 2>save.log
./sim QR57Info.gba 160 12:8 40 14:1 40 14:1 100 14:1 650 @converted >/dev/null 2>load.log
for f in oldfresh converted;do od -j $((0x3fb80)) -N8 -tx4 $f;done
tail -3 load.log
