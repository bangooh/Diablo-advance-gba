import mpyq,os
from pathlib import Path
from extract_assets import read_mpq
from pcm import convert
a=mpyq.MPQArchive(os.environ['D']+'/DIABDAT.MPQ',listfile=False)
for i,n in enumerate(['Bsmith44','Tavown36',None,'Witch38','Bmaid31','Pegboy32','Healer37','Storyt25','Drunk27']):
 if not n:continue
 p=f'npc{i}.wav'
 Path(p).write_bytes(read_mpq(a,'Sfx\\Towners\\'+n+'.wav'))
 print(i,n,len(convert(p)),round(len(convert(p))/6144,3))
