set -eu
for kind in mismatch damaged; do
 if [ "$kind" = mismatch ]; then args='110 b203ffcc=0 50'; else args='160 w202ba3c=0'; fi
 cp demo.sav tmp.sav
 SAVE=tmp.sav ./sim QR64Title.gba $args 12:8 40 @prior 14:1 100 @after >/dev/null 2>log
 echo "$kind"
 od -Ax -tx4 -j $((0x3ffc4)) -N16 prior
 od -Ax -tx4 -j $((0x29a84)) -N4 after
 od -Ax -tx4 -j $((0x2ba3c)) -N8 after
 cmp demo.sav tmp.sav
done
