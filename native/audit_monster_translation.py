"""Check every converted pixel against MPQ data and InitMonsterTRN semantics."""
from pathlib import Path
import argparse,collections,hashlib,json,re
import build_monsters as converter
ROOT=Path(__file__).resolve().parent
ap=argparse.ArgumentParser();ap.add_argument('mpq');args=ap.parse_args()
archive=converter.mpyq.MPQArchive(args.mpq,listfile=False)
pal=(ROOT/'L1.PAL').read_bytes()
palette=list(map(int,re.search(r'palette\[.*?\]\s*=\s*\{([^}]+)',(ROOT/'assets.h').read_text()).group(1).split(',')))
colors=[((v&31)*255//31,((v>>5)&31)*255//31,((v>>10)&31)*255//31) for v in palette]
mapping=[min(range(168),key=lambda j:sum((colors[j][k]-pal[i*3+k])**2 for k in range(3))) for i in range(256)]
assert mapping[0]==0
probe=bytearray(range(256));probe[239]=255
normalized=converter.normalize_translation(probe)
assert normalized[239]==normalized[255]==0
assert all(normalized[i]==probe[i] for i in range(256) if probe[i]!=255)
def metadata(path):
 block=re.search(r'monsterFrames\[\]=\{(.*?)\};',path.read_text(),re.S).group(1)
 return [tuple(map(int,row.split(','))) for row in re.findall(r'\{([^}]+)\}',block)]
old_meta=metadata(ROOT/'reference/v024-monster_assets.h');new_meta=metadata(ROOT/'monster_assets.h')
old=(ROOT/'reference/v024-monster-pixels.bin').read_bytes();new=(ROOT/'monster-pixels.bin').read_bytes()
assert len(old)==len(new) and len(old_meta)==len(new_meta)==3480
index=0;changed=0;transparent=0;affected_frames=0;by_type=[];contact_changes=[]
for record in converter.records():
 trn=converter.read_mpq(archive,record['translation']) if record['translation'] else bytes(range(256))
 stats={'name':record['name'],'changed_pixels':0,'affected_frames':0,'translation':record['translation']}
 for state,letter in enumerate('nwahds'):
  count=record['frames'][state]
  if not count:continue
  groups=converter.decode(converter.read_mpq(archive,record['path'].replace('%c',letter)),record['width'])
  for direction,group in enumerate(groups):
   for number,(height,rows) in enumerate(group[:count]):
    before=old_meta[index];after=new_meta[index];assert before[:5]==after[:5]
    if before[5:]!=after[5:]:
     assert state==4,'Only unused death-frame contact estimates may change'
     contact_changes.append({'frame':index,'state':state,'old':before[5:],'new':after[5:]})
    offset,w,h,ax,ay,*_=after;x0=record['width']//2-ax;y0=height-ay;frame_changes=0
    for y in range(h):
     for x in range(w):
      value=rows[y0+y][x0+x];at=offset+y*w+x
      if value<0:
       assert old[at]==new[at]==255;transparent+=1;continue
      translated=trn[value]
      corrected=0 if record['translation'] and translated==255 else translated
      assert old[at]==mapping[translated],(index,x,y,'baseline')
      assert new[at]==mapping[corrected],(index,x,y,'source translation')
      if old[at]!=new[at]:
       assert corrected==0 and translated==255 and new[at]==0
       frame_changes+=1
    changed+=frame_changes;stats['changed_pixels']+=frame_changes
    if frame_changes:affected_frames+=1;stats['affected_frames']+=1
    index+=1
 by_type.append(stats)
assert index==3480 and changed>0
result={'frames_checked':index,'bank_bytes':len(new),'changed_pixels':changed,'affected_frames':affected_frames,'transparent_pixels_preserved':transparent,'changes':by_type,'death_contact_metadata_changes':contact_changes,'pixel_bank_sha256':hashlib.sha256(new).hexdigest(),'source_rule':'reference/monster.cpp InitMonsterTRN: every TRN output 255 becomes 0 before Cl2ApplyTrans'}
(ROOT/'translation-audit.json').write_text(json.dumps(result,indent=2)+'\n')
print(json.dumps(result,indent=2))
