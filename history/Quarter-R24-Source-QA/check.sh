set -eu
gcc -O2 r32/stress.c -o r32/stress -lmgba
gcc -O2 suite/test.c -o suite/test -lmgba
ln -sf ../r24.gba r24/R24.gba
ln -sf ../r24.gba suite/R24.gba
(cd r24 && python3 cold.py && python3 save.py)
for i in angles campaign bridge story finish gates portal walls audit
do
  case "$i" in bridge|story) HOLDHP=1 python3 r24/$i.py ;; *) python3 r24/$i.py ;; esac
done
(cd suite && python3 flow.py && python3 savecheck.py && python3 extra.py && python3 verify.py)
