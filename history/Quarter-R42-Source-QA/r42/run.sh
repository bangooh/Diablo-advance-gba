set -e
export PYTHONPATH=.
P=../.build-venv/bin/python
for s in 0 123457 789013; do
 ( $P r42/fresh.py r42/test42.gba $s >r42/travel$s.log && $P r42/full.py r42/test42.gba $s >r42/run$s.log 2>r42/err$s ) &
done
wait
cat r42/err*
cd r42; ../$P summary.py
