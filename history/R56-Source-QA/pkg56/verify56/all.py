from pathlib import Path as P
import subprocess
from PIL import Image
cmd=['./sim','QR56Info.gba','-prop','30']
cases=[]
for hp in range(9):
 for mp in range(9):
  cmd.extend([f'b203fb80={hp+16*mp:x}','12']);cases.append((hp,mp,len(cmd)-1))
with open('settings.log','wb') as f:subprocess.run(cmd,check=True,stdout=subprocess.DEVNULL,stderr=f)
seen=[{},{}]
for hp,mp,n in cases:
 im=Image.frombytes('RGBA',(240,160),P(f'shots/{n:02}.rgb').read_bytes()).convert('RGB')
 for j,v in enumerate((hp,mp)):
  y=146+6*j
  crop=im.crop((17,y,28,y+5)).tobytes()
  assert seen[j].setdefault(v,crop)==crop,(hp,mp,n)
for r in seen:assert len(set(r.values()))==9
assert seen[0]==seen[1]
print('81 pairs OK')
