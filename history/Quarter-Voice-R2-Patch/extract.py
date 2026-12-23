from pcm import convert
import mpyq,os
from extract_assets import read_mpq
a=mpyq.MPQArchive(os.environ['D']+'/DIABDAT.MPQ',listfile=False)
for c,path in enumerate([r'Warrior\Warior',r'Rogue\Rogue',r'Sorceror\Mage']):
 for n in [69,70,71,97,96,98,99]:
  s='Sfx\\'+path+str(n)+'.wav'
  if c==0 and 96<=n<99:s=s.replace("Warior","Wario").replace("96.","96b.")
  f=f'{c}-{n}.wav'
  open(f,'wb').write(read_mpq(a,s))
  print(c,n,len(convert(f)))
for n in ['Bhit','Bhit1']:
 open(n+'.wav','wb').write(read_mpq(a,'Sfx\\Items\\'+n+'.wav'))
for n in ['Titlemov','Titlslct']:
 open(n+'.wav','wb').write(read_mpq(a,'Sfx\\Items\\'+n+'.wav'))
