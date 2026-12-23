set -e
export SAVES=1 FIGHT=1
LONG=1 VIDEO=1 bash case.sh after &
wait
bash case.sh host &
CLIENT=1 bash case.sh guest &
wait
WALK=1 bash case.sh walk &
wait
