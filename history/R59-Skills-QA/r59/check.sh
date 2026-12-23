set -eu
mkdir -p shots
for i in 0 1 2;do
  keys=()
  for ((j=0;j<i;j++)); do keys+=(12:80 25);done
  ./sim "$1" 160 12:8 40 14:1 40 14:1 60 "${keys[@]}" 16:0 40 14:1 45 14:1 100 160 12:4 30 >/dev/null 2>"$i.log"
  convert -size 240x160 -depth 8 rgba:shots/$((15+i*2)).rgb -alpha off "hud$i.png"
  od -Ax -tx1 -j $((0x28a2c)) -N32 ew
  convert -size 240x160 -depth 8 rgba:shots/$((17+i*2)).rgb -alpha off "$i.png"
done
convert 0.png 1.png 2.png +append -sample 200% ../R59-QuickSkills.png
