from views import *
def view(i):capture('up'+str(i),i,'clear 30 clear up')
pool(view,range(1,17))
for n,s,c in [('finalin',15,'clear down'),('finalout',16,'clear up'),('ossentry',6,'clear '+tp(8,8)+' 40 16:1 90 16:2 90 '+tp(30,69)),('questred','reg28/tests/slain/s','clear '+tp(19,16)),('churchroad','release/town/town',tp(17,55)),('caves',10,'clear '+tp(27,35))]:
 capture(n,s,c)
