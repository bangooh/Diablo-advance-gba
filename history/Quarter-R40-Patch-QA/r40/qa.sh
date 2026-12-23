set -e
sh r40/run.sh
export PYTHONPATH=.
P=../.build-venv/bin/python
f=r40/Quarter-R40-Skills-AutoPotion.gba
for i in save check book;do $P r40/$i.py $f >r40/$i.log;done
$P trial.py $f >r40/trial.log
diff r38/trial.log r40/trial.log
$P r38/test.py $f >r40/walls.log
tail -2 r40/walls.log; tail -2 r40/save.log; tail -2 r40/check.log
