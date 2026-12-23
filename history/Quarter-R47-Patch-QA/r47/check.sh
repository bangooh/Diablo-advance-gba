set -e
export PYTHONPATH=.
P=../.build-venv/bin/python
rom=r47/Quarter-R47-Hit-Death.gba
bash r47/run.sh >r47/results.log &
bash r47/qa.sh >r47/qa.log &
for i in 14 26 6 54 92 84 30 80; do $P r45/sound.py "$rom" "$i" >r47/s$i.log;done
wait
