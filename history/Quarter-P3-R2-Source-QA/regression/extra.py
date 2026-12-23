from savecheck import *
def trial(t):
 name,i,args,post=t
 p=Path(name);p.mkdir(exist_ok=True)
 sav=p/'save.sav'
 if sav.exists():sav.unlink()
 run(p,args+' 60 @before'+savekeys,'203fea0' in args,sav)
 x=(p/'before').read_bytes()
 y=run(p/'cold',reloadkeys+' @cold '+post,False,sav)
 c=(p/'cold/cold').read_bytes()
 def desc(m):return (m[0x26604+i],m[0x26614+i],m[0x25f70],list(j for j in m[0x29794:0x29a80:16] if j!=255),m[0x3a0dd],drops(m)[:3])
 print(name,desc(x),desc(c),desc(y),flush=True)
new=lambda i:start.replace('160 ',str(160+i)+' ')
tests=[('stone1',9,base,events['armor'][len(base):]),('again',14,events['guardian'],a*3),('again9',9,events['armor'],take(57,36)+take(57,23)),('realbut',6,new(1)+pos(16,55)+a+back*2,npc(2)),('offbut',6,new(0)+pos(16,55)+a+back*2,npc(2)),('realanvil',10,new(17)+' w2026624=ffff'+npc(0)+back*2,npc(0)),('waterclear',13,events['cleanwater'],''),('signmid',7,events['scroll2'],''),('gdrop',0,events['hand0_1']+back*2,take(54,24)),('ghand',0,events['gfull'],npc(0)+back*2+take(54,24))]
tests += [('tome',1,events['hand1_1']+back*2,''),('fungus',1,events['hand1_3']+back*2,''),('brain',1,events['braindrop'],take(32,45)),('potion',1,events['hand1_5']+back*2,take(47,8)+npc(3)+back*2),('rockpick',0,events['rock'],''),('anvilpick',10,events['anvil'],''),('mushpick',1,events['mushroom'],'')]
if __name__=='__main__':
 with ThreadPoolExecutor(4) as pool:list(pool.map(trial,tests))
