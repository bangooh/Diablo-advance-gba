set -e
export PYTHONPATH=.
P=../.build-venv/bin/python
for s in 0 123457 789013; do
 ( $P r45/fresh.py r45/Quarter-R45-Visual-Audio.gba $s >r45/travel$s.log && $P r45/full.py r45/Quarter-R45-Visual-Audio.gba $s >r45/run$s.log 2>r45/err$s ) &
done
wait
cat r45/err*
cd r45; ../$P summary.py
