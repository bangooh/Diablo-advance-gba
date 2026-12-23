set -e
export PYTHONPATH=.
P=../.build-venv/bin/python
for i in r40/check r40/save trial r38/test r41/angles;do
 n=$(basename "$i")
 $P $i.py r42/test42.gba >r42/$n.log
 tail -2 r42/$n.log
done
