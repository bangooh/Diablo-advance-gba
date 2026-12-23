set -e
mkdir -p shots
./sim QR65Link.gba 160 12:8 40 14:80 30 14:1 65 12:2 40 >/dev/null 2>l
for n in 08 10;do convert -size 240x160 -depth 8 rgba:shots/$n.rgb -alpha off $n.png;done
