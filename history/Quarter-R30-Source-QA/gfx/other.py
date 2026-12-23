from views import *
def do(t):capture(*t)
town='tests/town/s.30'
jobs=[('town',town,''),('church',town,'down'),('square',town,tp(49,47)),('cain',town,tp(54,16)),('lava',10,'clear '+tp(34,44)),('lake',2,tp(65,38)+' 30 16:1 80 ready 60 +s clear '+tp(22,15)),('red','reg30/tests/red/s','clear '+tp(19,16)),('lazarus','reg30/tests/wand/s','clear '+tp(57,13))]
jobs+=[('portal'+str(i),'reg30/tests/portal%d/s'%i,'clear')for i in [5,9,13]]
jobs+=[('home','reg30/tests/home5/s',tp(49,47))]
jobs+=[('obj'+str(k),1,'clear 40 down 10 b20375c0=1 w20375ca=980 w20375cc=2c80 b20375ce=%x b20375cf=0 '%k+tp(9,46)) for k in range(1,35)]
jobs=[j for j in jobs if isinstance(j[1],int) or Path(j[1]).exists()]
pool(do,jobs)
capture('clean','tests/gfxlake/s','clear b2026611=3 '+tp(22,15))
