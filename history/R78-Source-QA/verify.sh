set -eu
for hero in warrior rogue sorcerer;do
 python3 qa77.py "$1" "$hero" >/dev/null
 tail -1 "${1%.gba}$hero.log"
done
