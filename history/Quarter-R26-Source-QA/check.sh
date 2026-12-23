set -eu
gcc -O2 r32/stress.c -o r32/stress -lmgba
gcc -O2 suite25/test.c -o suite25/test -lmgba
ln -sf ../r26.gba r25/R25.gba
ln -sf ../r26.gba suite25/R25.gba
(cd r25 && python3 cold.py && python3 save.py)
for i in angles campaign bridge story finish gates portal walls audit
do
  case "$i" in bridge|story) HOLDHP=1 python3 r25/$i.py ;; *) python3 r25/$i.py ;; esac
done
(cd suite25 && python3 flow.py && python3 savecheck.py && python3 extra.py && python3 verify.py)
python3 r25/check.py
python3 r25/stairs.py >stairs.csv
python3 r25/long.py
python3 r25/churn.py
python3 r25/verify25.py
python3 r25/expiry.py
