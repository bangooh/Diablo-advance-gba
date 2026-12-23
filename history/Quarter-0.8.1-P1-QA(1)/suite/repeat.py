from bench import *
import lab
old=rom
new=next(Path('.').glob('*P1.gba')).resolve()
def scenarios(tag):
 for f in [8,12,16]:
  for k in (0,2,16,64,128):
   yield tag+'_%d_%d'%(f,k),load(f)+' w2028a48=7000'+pos(*dense(f))+f' 600:{k}'
 for f in range(17):
  yield tag+'v%d'%f,load(f)+' clear 120'
for tag,lab.rom in [('old',old),('new',new)]:
 many(scenarios(tag))
