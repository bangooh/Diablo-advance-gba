from pathlib import Path
import zipfile
with zipfile.ZipFile('Quarter-R32-Test-QA.zip','w',zipfile.ZIP_DEFLATED)as z:
 for pattern in ['qa32/*.py','qa32/core.c','qa32/continuous.csv','qa32/milestones.csv','qa32/normal.csv','qa32/r32test.gba.csv','qa32/rogue3?.csv','qa32/skills.log','qa32/damage-final.log','qa32/cont.log','qa32/extra.log','qa32/extra.csv','out/extra/keys','out/extra/*.png','qa32/captions.txt','qa32/route.txt','qa32/first/*.png','out/continuous/keys','out/continuous/*.png','out/rogue*/keys','out/rogue*/*.png','r32/start','r32/regression/load','r32/regression/save','Quarter-R32-Review.html','README-R32.md']:
  for p in Path().glob(pattern):
   if p.suffix=='.py' and p.stem not in 'build extract continuous extra seals core pad rogue skillxp damage natural package report'.split():continue
   z.write(p)
 z.write('qa32/inputs.txt')
