set -eu
for r in QR51HQ QR52Info; do
 ./sim $r.gba -prop w2028a4c=60 b20375c0=0 b20376f4=1 20 w2028a54=980 w2028a58=2c80 w2028a5c=980 w2028a60=2c80 w2028a64=980 w2028a68=2c80 w2028a6c=4 w2028a6e=6 b2028a70=1e w2028a74=80 12 24 10 12 clear 25 >/dev/null 2>$r.log
 cp shots/20.rgb $r.rgb
done
