set -e
mkdir -p "$1"
cp QR68Sync.gba pair.c test.sh h.sav g.sav "$1/"
cd "$1"
bash test.sh
