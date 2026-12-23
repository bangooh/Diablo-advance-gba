set -eu
for f in menu discover use target combat rogue grow blade service gearcheck guard40 guardbreak ai
do
  python3 r26/$f.py
done
