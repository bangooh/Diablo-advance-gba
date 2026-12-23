set -e
export PYTHONPATH=.
P=../.build-venv/bin/python
for s in 0 123457 789013; do
 ( $P r43/fresh.py r43/Quarter-R43-StableView.gba $s >r43/travel$s.log && $P r43/full.py r43/Quarter-R43-StableView.gba $s >r43/run$s.log 2>r43/err$s ) &
done
wait
cat r43/err*
cd r43; ../$P summary.py
