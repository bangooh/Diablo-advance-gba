set -e
export PYTHONPATH=.
P=../.build-venv/bin/python
for s in 0 123457 789013; do
 ( $P r46/fresh.py r46/Quarter-R46-Attack.gba $s >r46/travel$s.log && $P r46/full.py r46/Quarter-R46-Attack.gba $s >r46/run$s.log 2>r46/err$s ) &
done
wait
cat r46/err*
cd r46; ../$P summary.py
