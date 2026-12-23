set -eu
bash test.sh
for name in LATE RETRY BACK; do
 env "$name"=1 timeout 22 ./pair >/dev/null 2>"$name.log" || { tail -4 "$name.log";exit 1; }
 echo "$name PASS";tail -3 "$name.log"
done
