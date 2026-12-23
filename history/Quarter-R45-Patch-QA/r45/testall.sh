set -e
export PYTHONPATH=.
P=../.build-venv/bin/python
$P r45/build.py
rom=r45/Quarter-R45-Visual-Audio.gba
bash r45/qa.sh >r45/qa.log &
bash r45/run.sh >r45/results.log &
$P visual/cap.py $rom &
$P r44/capture.py $rom && $P r45/checkdots.py >r45/dots.log
for t in 14 26 6 30 54 92;do $P r45/sound.py $rom $t >r45/s$t.log;done
wait
