set -eu
load="160 12:8 40 14:1 40 14:1 100 14:1 650"
save="14:8 20 16:40 40 12:1 180 500"
cp second.sav history.sav
export SAVE=history.sav
./sim QR53Info.gba $load w30072d4=1e w30072c0=11 w3007428=3456 $save >/dev/null 2>history.log
./sim QR53Info.gba $load >/dev/null 2>>history.log
python - <<'PY'
from pathlib import Path
import struct
b=Path('iw').read_bytes()
v=tuple(struct.unpack_from('<I',b,i)[0] for i in [0x72d4,0x72c0,0x7428])
print('reload',v)
assert v==(30,17,0x3456)
PY
./sim QR53Info.gba $load w30072d4=1e 14:8 20 16:40 40 12:1 180 500 >/dev/null 2>>history.log
