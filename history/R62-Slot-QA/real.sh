set -eu
mkdir -p shots
./sim "$1" 160 12:8 40 14:1 40 14:1 60 12:80 25 12:80 25 16:0 40 14:1 45 14:1 100 160 12:8 25 12:4 25 12:100 25 12:20 25 12:1 25 12:2 25 12:2 25 @a 65:4 25 @b 12:4 25 @c >/dev/null 2>out
for j in 29 33 36 39;do convert -size 240x160 -depth 8 rgba:shots/$j.rgb -alpha off $j.png; done
for f in a b c;do od -Ax -tx1 -j $((0x28a3c)) -N12 $f;done
