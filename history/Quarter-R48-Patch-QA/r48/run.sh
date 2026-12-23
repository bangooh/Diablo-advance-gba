set -e
export PYTHONPATH=.
P=../.build-venv/bin/python
for s in 0 123457 789013; do
 ( $P r48/fresh.py r48/Quarter-R48-Projection.gba $s >r48/travel$s.log && $P r48/full.py r48/Quarter-R48-Projection.gba $s >r48/run$s.log 2>r48/err$s ) &
done
wait
cat r48/err*
cd r48; ../$P summary.py
