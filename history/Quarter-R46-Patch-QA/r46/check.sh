set -e
export PYTHONPATH=.
P=../.build-venv/bin/python
rom=r46/Quarter-R46-Attack.gba
bash r46/run.sh >r46/results.log &
bash r46/qa.sh >r46/qa.log &
for i in 14 26 6 54 92 84 30 80; do $P r45/sound.py "$rom" "$i" >r46/s$i.log;done
wait
