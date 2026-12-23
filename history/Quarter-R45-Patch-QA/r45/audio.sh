set -e
export PYTHONPATH=.
P=../.build-venv/bin/python
D=visual/Quarter-R45-Visual-Audio
rom=r45/Quarter-R45-Visual-Audio.gba
$P r45/sound.py $rom 14 0 0 >r45/mute.log
mv "$D/mob14.wav" "$D/mute.wav"
$P r45/sound.py $rom 14 5 5 >r45/bgm.log
mv "$D/mob14.wav" "$D/bgm.wav"
$P r45/sound.py $rom 14 >r45/s14.log
$P - <<'PY'
from pathlib import Path
import wave,csv
d=Path('visual/Quarter-R45-Visual-Audio')
def raw(t):
 with wave.open(str(d/(t+'.wav')),'rb') as f:return f.readframes(f.getnframes())
print('mute',max(map(abs,memoryview(raw('mute')).cast('h'))))
with wave.open('r45/preview.wav','wb') as w:
 w.setparams((1,2,32768,0,'NONE',''))
 for t in ['mob14','mob26','mob6','mob54','mob92','bgm']:
  data=raw(t);print(t,max(map(abs,memoryview(data).cast('h'))))
  w.writeframes(data[:(163840 if t=='mob92' else 98304)])
rows=[list(map(int,r)) for r in list(csv.reader(open('r45/roster.csv')))[1:]]
print(len(rows),len(set(r[1] for r in rows)),min(r[3] for r in rows),[r for r in rows if r[2]<0 or r[3]==0][:10])
PY
ffmpeg -loglevel error -y -i r45/preview.wav -b:a 128k r45/Quarter-R45-Attacks.mp3
