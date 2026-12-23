from pathlib import Path
import re,struct
from floor_camera import floor_geometry,values
R=Path(__file__).resolve().parent
sine=list(map(int,re.search(r'sine\[.*?\]\s*=\s*\{([^}]+)',(R/'assets.h').read_text())[1].split(',')))
rows=[];offs=[];count=0
for y in range(112):
 offs.append(count);g=floor_geometry(y)
 if y%2 or g is None:continue
 fw,side,step=g;vis=[x for x in range(240) if ((side+step*x)>>8)**2+fw*fw<(5*256)**2]
 if not vis:continue
 a=min(vis)&~1;b=(max(vis)+2)&~1;rows.append((a,b,fw,side,step));count+=(b-a)//2
out=bytearray()
for yaw in range(256):
 sn=sine[yaw];cs=sine[(yaw+64)&255]
 for a,b,fw,side,step in rows:
  for x in range(a,b,2):
   sx=(side+step*x)>>8;out+=struct.pack('<hh',(sx*cs+fw*sn)>>8,(fw*cs-sx*sn)>>8)
(R/'fast-floor-rotations.bin').write_bytes(out)
(R/'fast_floor_rotations.h').write_text('#define FAST_FLOOR_SAMPLES '+str(count)+'\nstatic const unsigned short fastFloorRow[112]={'+','.join(map(str,offs))+'};\n')
(R/'fast_floor_bank.s').write_text('.section .rodata\n.balign 4\n.global floorRotations\nfloorRotations:\n.incbin "fast-floor-rotations.bin"\n')
print('fast floor',count,len(out))
