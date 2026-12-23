from game import *
def gear():
 for i in (8,12,14,88,93,4):
  yield 'kit%d'%i,load(0)+f' w20297a4={0x1800+i:x} b20297a6=0 25'+inv+' @pre 15:1 45 @act 14:40 45 15:1 40 @end 14:2 35 14:2 45'
  yield 'use%d'%i,load(0)+f' w20297a4={0x1800+i:x} b20297a6=0 25'+inv+' @pre 15:100 45 @act 14:1 45 @end 14:2 35 14:2 45'
if __name__=='__main__':many(gear())
