set -e
export PYTHONPATH=.
P=../.build-venv/bin/python
for s in 0 123457 789013; do
 ( $P r47/fresh.py r47/Quarter-R47-Hit-Death.gba $s >r47/travel$s.log && $P r47/full.py r47/Quarter-R47-Hit-Death.gba $s >r47/run$s.log 2>r47/err$s ) &
done
wait
cat r47/err*
cd r47; ../$P summary.py
