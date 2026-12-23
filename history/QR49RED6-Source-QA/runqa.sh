set -eu
mkdir -p shots result
gcc -I$T/include sim.c -L$LD_LIBRARY_PATH -lmgba -O2 -o sim
r=QR49RED6.gba
o=Quarter-R48-Projection.gba
new="160 12:8 40 14:1 40 14:1 60 16:0 40 14:1 45 14:1 100 160"
load="160 12:8 40 14:1 40 14:1 100 14:1 650"
save="14:8 20 16:40 40 12:1 180 500"
testrom(){
 export SAVE=$1.sav
 local name=$1
 if [ "$2" = empty ];then rm -f "$SAVE";else cp "$2.sav" "$SAVE";fi
 shift 2
 ./sim "$@" @$name.ew >/dev/null 2>result/$name.log
 grep -E 'seal|blocked|injected| m' result/$name.log |tail -4
 od -j199424 -N12 -tx4 $name.ew
 python snap.py $(printf '%02d' $#)
 cp $(printf '%02d' $#).png result/$name.png
}
testrom origin empty $o $new $save
testrom fresh empty $r $new $save
testrom town fresh $r $load
testrom first origin $r $load @from48 w2025f98=1180 w2025f94=3a80 w2032342=11 w2032340=8000 w2032346=3a w2032344=8000 18 12:1 620 @before1 $save
testrom second first $r $load @load1 clear down 18 12:1 700 @before2 $save
testrom reload2 second $r $load
testrom reverse second $o $load
testrom rogue second $r 160 12:8 40 14:1 40 14:80 20 14:1 60 14:80 20 14:1 50 14:1 50 14:1 450 $save
testrom loadrogue rogue $r $load
for i in 1 2 3 4;do testrom fault$i second $r $load fault$i $save;done
testrom recovered fault3 $r $load
