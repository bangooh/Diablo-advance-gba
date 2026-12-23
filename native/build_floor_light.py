from pathlib import Path
import hashlib,math
from floor_camera import floor_geometry,values
R=Path(__file__).resolve().parent
bank=bytearray()
radius=values["VISIBILITY_TILES"]*256
for y in range(values["VIEW_HEIGHT"]):
 light=[15]*240
 geometry=floor_geometry(y)
 if geometry is not None:
  fw,side,step=geometry
  for x in range(240):
   d=math.isqrt(((side+step*x)>>8)**2+fw*fw)
   light[x]=15 if d>=radius else d*15//radius
 seen=[x for x,l in enumerate(light) if l<15]
 if seen:
  for x in range(min(seen)&~1,(max(seen)+2)&~1,2):bank.append(light[x]|light[x+1]<<4)
(R/'floor-light.bin').write_bytes(bank)
(R/'floor_light_bank.s').write_text('@ SHA256 '+hashlib.sha256(bank).hexdigest()+'\n.section .rodata\n.balign 4\n.global floorPackedLight\nfloorPackedLight:\n.incbin "floor-light.bin"\n')
print('Exact packed floor light:',len(bank),'bytes')
