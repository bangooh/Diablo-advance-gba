set -eu
gcc -shared -fPIC -O2 -I blast blastwrap.c blast/blast.c -o blast.so
python3 make20.py >r20/build.log
cd r20
python3 cold.py
python3 scenes.py
python3 check20.py >checks.log
python3 finish.py >finish.log
python3 save.py >save.log
python3 stress.py >stress.log
