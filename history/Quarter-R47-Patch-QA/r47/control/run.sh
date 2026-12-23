set -e
export PYTHONPATH=.
P=../.build-venv/bin/python
for s in 0 123457 789013; do
 ( $P r47/control/fresh.py r47/control/Quarter-Control.gba $s >r47/control/travel$s.log && $P r47/control/full.py r47/control/Quarter-Control.gba $s >r47/control/run$s.log 2>r47/control/err$s ) &
done
wait
cat r47/control/err*
cd r47/control; ../../$P summary.py
