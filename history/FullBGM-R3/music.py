from pathlib import Path
import os,mpyq
from mpq_read import read_mpq
a=mpyq.MPQArchive(os.environ['MPQ'],listfile=False)
for folder,names in [('music','dintro dtowne dlvla dlvlb dlvlc dlvld'),(r'Sfx\Items','Titlemov Titlslct')]:
 for n in names.split():
  data=read_mpq(a,folder+chr(92)+n+'.wav')
  Path(n+'.wav').write_bytes(data)
