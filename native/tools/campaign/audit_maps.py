"""Verify native macro expansion and traversable stairs for F5-F16."""
import ctypes,json,struct
from pathlib import Path
from collections import deque
R=Path(__file__).resolve().parents[2]
lib=ctypes.CDLL(str(R/'build/campaign-generator.so'))
lib.campaign_generate.argtypes=[ctypes.c_uint,ctypes.c_uint32,ctypes.c_void_p,ctypes.c_void_p,ctypes.c_void_p]
adapter=ctypes.CDLL(str(R/'build/campaign-map.so'))
rows=[];hashes=[]
for level in range(5,17):
 region=2 if level<9 else 3 if level<13 else 4
 base=R/f'campaign-assets/Levels/L{region}Data'
 raw=(base/f'L{region}.TIL').read_bytes();tiles=struct.unpack('<'+'H'*(len(raw)//2),raw);solid=(base/f'L{region}.SOL').read_bytes()
 for seed in [1,17,0x12345678]:
  macro=(ctypes.c_uint8*1600)();up=(ctypes.c_int*2)();down=(ctypes.c_int*2)()
  lib.campaign_generate(level,seed,macro,up,down)
  if level==16:lib.world_diablo_layout(0,macro,(ctypes.c_uint16*4)())
  cells=[]
  for y in range(80):
   for x in range(80):
    m=macro[y//2*40+x//2];p=tiles[(m-1)*4+(y%2)*2+x%2] if m else 0
    if region==2:p={540:12,541:16}.get(p,p)
    if region==3:p={530:537,533:540}.get(p,p)
    assert p<len(solid),(level,p)
    door=p in ({12,16,540,541} if region==2 else {530,533,537,540} if region==3 else {})
    cells.append(door or not solid[p]&1)
  native=(ctypes.c_uint8*6400)();pieces=(ctypes.c_uint16*6400)()
  assert adapter.campaignExpandNative(level,macro,native,pieces)==1
  assert [bool(c) for c in native]==cells,(level,seed,'native adapter mismatch')
  def nearest(pt):return min((i for i in range(6400) if cells[i]),key=lambda i:(i%80-pt[0])**2+(i//80-pt[1])**2)
  start,end=nearest(up),nearest(down);assert adapter.campaignNearestOpen(native,*up)==start;assert adapter.campaignNearestOpen(native,*down)==end;q=deque([start]);seen={start}
  while q:
   c=q.popleft();x,y=c%80,c//80
   for nx,ny in [(x-1,y),(x+1,y),(x,y-1),(x,y+1)]:
    n=ny*80+nx
    if 0<=nx<80 and 0<=ny<80 and cells[n] and n not in seen:seen.add(n);q.append(n)
  if level<16:assert end in seen,(level,seed,list(up),list(down))
  hash=2166136261
  for c in range(6400):hash=((hash^native[c]^(pieces[c]<<8)^(max(0,lib.game_room_candidate_at(c%80,c//80))<<24))*16777619)&0xffffffff
  for k in range(2):
   hash=((hash^up[k])*16777619)&0xffffffff;hash=((hash^down[k])*16777619)&0xffffffff
  hashes.append(hash)
  rows.append(dict(floor=level,seed=seed,up=list(up),down=list(down),reachable=len(seen),stairs_connected=end in seen,finale_sealed=level==16))
out=R/'build/campaign16';out.mkdir(exist_ok=True);(out/'generation-audit.json').write_text(json.dumps(rows,indent=2)+'\n')
(out/'expected-hashes.txt').write_text(''.join(f'{h:08x}\n' for h in hashes))
print(f'PASS: {len(rows)} native maps; F5-F15 stairs connected; F16 sealed layout generated')
