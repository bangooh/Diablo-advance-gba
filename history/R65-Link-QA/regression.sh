set -eu
mkdir -p shots
cp source.sav test.sav
SAVE=test.sav ./sim QR65Link.gba 160 12:8 40 14:80 30 14:1 65 12:4 30 12:2 40 12:40 30 14:1 100 14:1 100 14:1 650 >/dev/null 2>return.log
grep 'm0 t0 lv1 hp70' return.log
cmp source.sav test.sav
