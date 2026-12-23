set -eu
gcc -DSTATE_ADDR=0x$(awk '$3=="link_state"{print $1}' sym) -O2 -I$T/include pair.c -L$LD_LIBRARY_PATH -lmgba -o pair
timeout 25 ./pair >/dev/null 2>pair.log
for i in host guest;do convert -size 240x160 -depth 8 rgba:$i.rgb -alpha off $i.png;done
convert host.png guest.png +append -sample 250% pair.png
