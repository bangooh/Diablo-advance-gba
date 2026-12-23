from views import *
def shot(t):
 n,s,c=t
 b=capture(n,s,c,'r28.gba');print(n,b[0x29a98]+1,b[0x25fac])
jobs=[('oss'+str(i),6,'clear '+tp(8,8)+' 40 16:1 90 '+c+' 40 16:1 90 ready 300 clear up ')for i,c in enumerate([tp(30,69),'b203ab14=12 down ',' 15:2 65 b203ab14=12 down ', '15:2 70 '+tp(30,69)])]
jobs+=[('v'+str(j),'release/town/town',tp(x,y))for j,(x,y) in enumerate([(15,59),(16,57),(18,57),(17,56),(51,16),(54,17),(50,15),(70,67)])]
jobs+=[('shelf'+str(i),5,'clear '+tp(20,21+i))for i in (-1,1,2)]
jobs+=[('stand'+str(i),1,'clear w20375c0=1 w20375ca=980 w20375cc=2c80 b20375ce=%x b20375cf=0 w20375c4=0 '%i+tp(9,46))for i in (3,7,28,29,30,31,34)]
pool(shot,jobs)
