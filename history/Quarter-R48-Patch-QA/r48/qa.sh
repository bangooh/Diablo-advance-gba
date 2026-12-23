set -e
export PYTHONPATH=.
P=../.build-venv/bin/python
for i in r40/check r40/save trial r38/test r41/angles;do
 n=$(basename "$i")
 $P $i.py r48/Quarter-R48-Projection.gba >r48/$n.log
 tail -2 r48/$n.log
done
