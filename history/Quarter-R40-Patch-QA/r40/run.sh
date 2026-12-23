set -e
export PYTHONPATH=.
P=../.build-venv/bin/python
$P r40/build.py
$P r40/ui.py r40/Quarter-R40-Skills-AutoPotion.gba >r40/ui.log
tail -10 r40/ui.log
