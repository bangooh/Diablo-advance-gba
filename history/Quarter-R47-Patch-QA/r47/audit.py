import csv,glob,statistics,struct
from pathlib import Path
from PIL import Image
for path in ['r46/R46-samples.csv','r47/control/Control-samples.csv','r47/R47-samples.csv']:
 rows=list(csv.DictReader(open(path)))
 assert len(rows)==194
 for mode in ['walk','fight']:
  r=[x for x in rows if x['mode']==mode and x['floor']!='0']
  print(path,mode,len(r),round(statistics.mean(float(x['fps']) for x in r),3),min(float(x['lowest60fps']) for x in r))
for mode in ['idle','clear','walk','fight']:
 paths=glob.glob('r47/[0-9]*/*-'+mode+'.png')
 print(mode,len(paths),sum(Image.open(i).tobytes()==Image.open(i.replace('r47/','r47/control/')).tobytes() for i in paths))
def walls(filename):
 b=Path(glob.glob(filename)[0]).read_bytes()[0x29f180:0x45fe80]
 return [b[i:i+2560:32] for i in struct.unpack_from('<31424I',b)]
assert walls('r46/*.gba')==walls('r47/*.gba')
print('Identical wall columns 31424')
rows=list(csv.DictReader(open('r47/forced.csv')))
assert len(rows)==486 and all(x['id'] in (x['expected1'],x['expected2']) and (x['remaining']=='0')==(x['hp']=='1') and int(x['peak'])>0 for x in rows)
print('Forced damage checks 486')
