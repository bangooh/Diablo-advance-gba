from probe import *
from shutil import copyfile
from itertools import chain
events=dict(chain(prep(),check(),play(),seq(),last(),special(),probe()))
events['deadlord']=events['warstart']+kill(78,104)
events['lord']=load(16)+q(5,2)+kill(48,96)+' 800'
events['king2']=events['lair']+take(19,31)
events['harlequin']=events['ogden']+back*2+take(47,25)
events['water2']=events['hand13_2']+back*2+take(47,8)
events['anvil3']=town(0)+q(0,3,2)+q(10,2,1)+item(89)+npc(0)+back*2+take(54,24)
events['veil']=events['elixir']+take(71,35)
events['cleaver']=events['kill6']+take(32,32)
finals='gfull hand1_6 ghit zhit veil lord cleaver harlequin optic armor anvil3 deadlord king2 water2 guardian final'.split()
savekeys=' '+Path('save').read_text().strip()+' 150'
reloadkeys=Path('load').read_text()+' 14:1 430'
def test(i):
 name=finals[i]
 args=events[name]
 if i==1:args+=back*2
 p=Path('Q%02d'%i);p.mkdir(exist_ok=True)
 sav=p/'save.sav'
 if sav.exists():sav.unlink()
 m=run(p,args+' 90 @before'+savekeys,'203fea0' in args,sav)
 before=(p/'before').read_bytes()
 after=run(p/'cold',reloadkeys,False,sav)
 def desc(x):return (x[0x26604+i],x[0x26614+i],x[0x25f70],x[0x29a98],[j for j in x[0x29794:0x29a80:16]if j!=255],x[0x3a0dd])
 print(i,name,desc(before),desc(after),before[0x26604:0x26624]==after[0x26604:0x26624],flush=True)
if __name__=='__main__':
 patch()
 with ThreadPoolExecutor(5) as pool:list(pool.map(test,range(16)))
