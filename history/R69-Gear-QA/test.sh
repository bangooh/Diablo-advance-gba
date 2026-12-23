set -eu
mkdir -p shots
gcc -O2 -I$T/include pair.c -L$LD_LIBRARY_PATH -lmgba -o pair
timeout 140 ./pair >/dev/null 2>pair.log
