set -e
rom=$(realpath *0.8.1.gba)
runner=$(realpath check)
for i in 0 1 2 3 4 5; do
 (
 mkdir -p run$i/shots; cd run$i
 init="160 12:8 40 14:1 40 14:1 60 16:0 40 14:1 45 14:1 100"
 case $i in
  0) init=""; f=5800;;
  1) f=17600;;
  2) init="$init w2025fac=0"; f=16100;;
  3) init="$init w2025fac=0 w2029a98=4"; f=21200;;
  4) init="$init w2025fac=0 w2029a98=8"; f=18200;;
  5) init="$init w2025fac=0 w2029a98=c"; f=15500;;
 esac
 "$runner" "$rom" $init 2500 $((f-2800)) 300 >/dev/null 2>log
 tail -1 log
 ) &
done
wait
