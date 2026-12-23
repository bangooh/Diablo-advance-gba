from game import *
def jobs2():
 for t in range(3):
  for k in range(3):
   mp=' w203d4d8=8 w2037750=8' if t==2 and k==2 else ''
   yield 'arena%d%d'%(t,k),load(1)+sel*t+' clear'+pos(55,59)+['',' w2029794=1e08',' w2029794=190b'][t]+' w2028a54=3880 w2028a58=3b80 w2028a6c=1000 w2028a6e=1000 b2028a70=16 15'+mp+f' @pre 16:{k} @act 32 @mid 95:{k} 45'
 for j in [8,12,14,88,93,4]:
  yield 'put%d'%j,load(0)+f' w20297a4={0x1800+j:x} b20297a6=2c 25'+inv+' 15:1 45 15:40 45 15:1 45 15:2 50'
 for i in range(3):
  for d in range(3):
   yield 'bal%d%d'%(i,d),new(i,d).replace('14:1 150','14:1 150')+' down 20 15:1 140 ready 70'
if __name__=='__main__':many(jobs2())
