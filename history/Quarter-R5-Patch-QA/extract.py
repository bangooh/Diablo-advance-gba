import mpyq,os
from pathlib import Path
from extract_assets import read_mpq
from pcm import convert
a=mpyq.MPQArchive(os.environ['D']+'/DIABDAT.MPQ',listfile=False)
for i,n in enumerate(['Butcher','Sking01','Laz01','Warlrd01','Garbud01','Zhar01','Snot01','DiabloD']):
 p=f'{n}.wav'
 Path(p).write_bytes(read_mpq(a,'Sfx\\Monsters\\'+n+'.wav'))
 print(i,n,len(convert(p)),round(len(convert(p))/6144,3))
