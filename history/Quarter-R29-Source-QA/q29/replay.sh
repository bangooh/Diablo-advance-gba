set -eu
python3 q29/build.py
cp r29.gba Diablo-Quarter-v0.8.1-P3-R29.gba
bash q29/regression.sh
cp -r reg29d/r32 .
python3 q29/replay.py
python3 q29/batch.py
python3 q29/routes.py
python3 q29/angles.py
python3 q29/report.py
