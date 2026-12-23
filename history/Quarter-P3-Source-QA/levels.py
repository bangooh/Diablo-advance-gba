from qa import *
if __name__=='__main__':
 many([('gain%d'%k,start+' w3007114=0 w3007118=%x 90 '%k+enter+' 500') for k in (1,5,10)]+[('stack','-../../p1/map/s1 clear w3007114=0 90 w203ff28=5 w203ff2c=10 w203ff30=4 w203ff34=43 w203ff38=e1 w203ff3c=5 25 70')])
