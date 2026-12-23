set -e
EXIT=1 SAVES=1 GUESTSTAIRS=1 bash case.sh stairs &
EXIT=1 bash case.sh empty &
wait
export SAVES=1 FIGHT=1 GEAR=1
MIX=1 bash case.sh mix &
MIX=1 CLIENT=1 bash case.sh bow &
wait
MAGE=1 CLIENT=1 bash case.sh mage &
(cd single && bash verify.sh >check.txt) &
wait
