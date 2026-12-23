from lab import *
from PIL import Image
def group(names,file):
 out=Image.new('RGB',(720,160*((len(names)+2)//3)))
 for j,n in enumerate(names):out.paste(Image.open('tests/'+n+'/end.png'),(j%3*240,j//3*160))
 out.save('r26/'+file+'.png')
def spell(t):
 n='probe26'+str(t)
 run(n,5,'clear b203a0d7=1 w2039f80=7000 50 14:8 25 14:100 40 '+('14:10 24 '* (t%3))+('14:80 24 '*(t//3))+' 20 +s')
 return n
xy=[(54,24),(47,25),(16,55),(72,67),(35,21),(3,34),(47,8),(54,16),(63,3)]
def npc(t):
 n='npc26'+str(t);run(n,None,Path('r32/start').read_text()+' 120 w2029720=2710 '+tp(*xy[t])+' 25 15:1 80 +s');return n
if __name__=='__main__':
 group(pool(spell,range(6)),'spells')
 group(pool(npc,range(9)),'shops')
