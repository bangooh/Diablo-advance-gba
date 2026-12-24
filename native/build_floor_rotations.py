"""Exact quarter-turn-symmetric cache for the existing floor sampler.
Store integer coordinates doubled plus a nonzero-fraction flag. Negation then
preserves floor rounding: floor(-n/256) == (-encoded)>>1. All 256 angles remain.
"""
from pathlib import Path
import hashlib,json,re,struct,sys
from floor_camera import floor_geometry,values
ROOT=Path(__file__).resolve().parent
s=(ROOT/'assets.h').read_text();sine=list(map(int,re.search(r'sine\[.*?\]\s*=\s*\{([^}]+)',s)[1].split(',')))
assert len(sine)==256 and all(sine[(a+128)&255]==-sine[a] for a in range(256))
rows=[]
radius=values["VISIBILITY_TILES"]*256
for y in range(values["VIEW_HEIGHT"]):
 geometry=floor_geometry(y)
 if geometry is None:continue
 fw,side,step=geometry
 visible=[x for x in range(240) if ((side+step*x)>>8)**2+fw*fw<radius**2]
 if visible:rows.append((min(visible)&~1,(max(visible)+2)&~1,fw,side,step))
bank=bytearray();count=sum(b-a for a,b,*_ in rows)
for angle in range(64):
 sn=sine[angle];cs=sine[angle+64]
 for a,b,fw,side,step in rows:
  for x in range(a,b):
   sx=(side+step*x)>>8;nx=sx*cs+fw*sn;nz=fw*cs-sx*sn
   tx=(nx>>8)*2+int((nx&255)!=0);tz=(nz>>8)*2+int((nz&255)!=0)
   assert -32768<tx<32768 and -32768<tz<32768
   bank.extend(struct.pack('<hh',tx,tz))
digest=hashlib.sha256(bank).hexdigest();(ROOT/'floor-rotations.bin').write_bytes(bank)
if '--sight' in sys.argv:
    # These later options are absent from the Sight camera contract.
    values = {k:v for k,v in values.items() if k not in ('TOWN_CAMERA_DISTANCE_PERCENT','CAMERA_UPRIGHT_WALLS')}
camera_check=" || ".join(f"{name} != {value}" for name,value in values.items())
(ROOT/'floor_rotations.h').write_text(f"""/* Exact floor samples for 64 bases; sign/swap recovers all 256 angles. */
#define FLOOR_ROTATION_SAMPLES {count}
extern const unsigned floorRotations[];
#if {camera_check}
#error "Regenerate floor rotations for the changed camera/visibility settings"
#endif
""")
(ROOT/'floor_rotation_bank.s').write_text('@ Pixel SHA256: '+digest+'\n.section .rodata\n.balign 4\n.global floorRotations\nfloorRotations:\n.incbin "floor-rotations.bin"\n')
(ROOT/'floor-rotation-manifest.json').write_text(json.dumps(dict(samples=count,stored_angles=64,runtime_angles=256,bytes=len(bank),sha256=digest,encoding='signed int16: 2*floor(n/256) + (fraction != 0)'),indent=2)+'\n')
print('Exact floor rotation bank:',count,'samples,',len(bank),'bytes')
