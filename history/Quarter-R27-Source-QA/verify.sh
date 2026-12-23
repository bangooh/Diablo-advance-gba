#!/bin/bash
set -eu
export PYTHONPATH=r26
python3 p27/build.py
cp -R pack25/r32 .
gcc -O2 r32/stress.c -lmgba -o r32/stress
gcc -O3 -shared -fPIC p27/core.c -lmgba -o p27/meter.so
gcc -O3 p27/roll.c -lmgba -o p27/roll
gcc -O3 p27/power.c -lmgba -o p27/power
bash p27/regress.sh
(cd p27; python3 off.py)
python3 prepare.py
for v in 26 27;do
 p27/roll r$v.gba tests/cls260/s p27/ordinary$v.csv 4000 6 10 14 22 30 34 181 230
 p27/roll r$v.gba tests/cls260/s p27/leaders$v.csv 240 $(seq 105 176)
done
p27/power r27.gba tests/cls260/s p27/power.csv
python3 p27/power.py
python3 p27/summary.py
for i in 0 1 2 3; do python3 p27/spell.py $i; python3 p27/other.py $i; done
for t in classes duration retarget saveitem retry dropcheck;do python3 p27/$t.py;done
