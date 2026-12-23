from route import *
s='hour.sav'
assert not Path(s).exists()
args=start+''.join(' 18000 w2029720=%x 30'% (0x3100+i)+save+' 15:2 70 15:2 70' for i in range(12))
trial(('hour',args,s))
