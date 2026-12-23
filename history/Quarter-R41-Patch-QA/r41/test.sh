set -e
export PYTHONPATH=.
P=../.build-venv/bin/python
old=r40/Quarter-R40-Skills-AutoPotion.gba
new=r41/Quarter-R41-NPC-Lamp.gba
for f in "$old" "$new"; do
 $P r41/angles.py "$f" >r41/$(basename "$f").log
 $P visual/town.py "$f"
done
$P trial.py "$new" >r41/trial.log
diff r40/trial.log r41/trial.log
$P r40/check.py "$new" >r41/check.log
diff r40/check.log r41/check.log
$P r40/save.py "$new" >r41/save.log
diff r40/save.log r41/save.log
