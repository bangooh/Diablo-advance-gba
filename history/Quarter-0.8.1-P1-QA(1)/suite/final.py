from battle import *
from bench import dense
def more():
 yield 'recovery','-../char20/enemy clear w2039f80=200 20 16:2 100 @during 130 30:40 @stop 130'
 yield 'barrage',load(2)+sel+' w2029794=1e08'+pos(*dense(2))+' @pre 16:2 @during 55 70'
 for i in [8,12,14,88,93,4]:
  yield 'equip%d'%i,load(0)+f' w20297a4={0x1800+i:x} b20297a6=c 25'+inv+' @pre 15:1 45 @act 14:40 45 15:1 40 @end 14:2 35 14:2 45'
if __name__=='__main__':many(more())
