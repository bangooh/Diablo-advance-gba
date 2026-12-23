set -eu
mkdir -p shots
args=(-town-test 40)
for i in 0 1 2 3 4 5 6 7 8;do args+=("b203fb80=$i$i" 26);done
./sim "$1" "${args[@]}" >/dev/null 2>values.log
for i in 0 1 2 3 4 5 6 7 8;do
 convert -size 240x160 -depth 8 rgba:shots/$(printf '%02d' $((5+2*i))).rgb -alpha off -crop 30x20+2+138 +repage "$i-value.png"
done
convert ?-value.png +append -sample 400% values.png
