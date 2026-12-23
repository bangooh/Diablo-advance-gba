from game import *
from bench import dense
def crowd():
 for j in (1,2,3,5,8,13,16):
  for k in [1,2]:
   yield 'volley%d_%d'%(j,k),load(j)+sel+' w2029794=1e08 w2028a48=2000'+pos(*dense(j))+f' @pre 18:{k} @act 50 120:{k} 30'
 for j in (1,2,3):
  yield 'mind%d'%j,load(1)+sel*2+' clear w2039f7c=8 w2037750=8 w203d4dc=8 w203d4d8=8 20 15:2 100 150'
if __name__=='__main__':many(crowd())
