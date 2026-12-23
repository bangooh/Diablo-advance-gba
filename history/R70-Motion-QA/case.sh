set -e
mkdir -p "$1"
ln -sf "${ROM:-../QR70Motion.gba}" "$1/QR70Motion.gba"; cp pair.c test.sh h.sav g.sav "$1/"
cd "$1"
bash test.sh
