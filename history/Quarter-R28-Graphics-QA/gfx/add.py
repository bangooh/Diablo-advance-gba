from views import *
def scene(q):
 n,s,c=q
 b=capture(n,s,c,'r28.gba')
 print(n,b[0x29a98]+1,b[0x25fac])
jobs=[('village'+str(i),'release/town/town',tp(x,y))for i,(x,y)in enumerate([(17,55),(48,8),(48,25),(49,14),(73,67),(19,58),(54,16),(67,19),(49,47),(17,58)])]
jobs+=[('waterin',2,'clear '+tp(65,38)),('waterout','tests/gfxlake/s','clear up'),('bonesin',6,'clear '+tp(30,69)),('kingin',3,'clear b2026610=2 b2026620=1 b203ab14=13 down '),('kingout',3,'clear b2026610=2 b2026620=1 b203ab14=13 down 20 16:1 80 ready 420 clear up '),('bonesout',6,'clear '+tp(8,8)+' 20 16:1 60 b203ab14=12 down 20 16:1 80 ready 300 clear up '),('well1',1,'clear '+tp(17,15)),('well2',2,'clear '+tp(44,50)),('well3',5,'clear '+tp(12,13))]
pool(scene,jobs)
