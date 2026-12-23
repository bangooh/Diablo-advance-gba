from battle import *
def targeted():
 for t in range(3):
  for k in (1,2):
   m=Path('char%d0/first'%t).read_bytes()
   x,y=rd(m,0x28a54)//256,rd(m,0x28a58)//256
   mp=' w203d4dc=8' if (t,k)==(2,2) else ''
   yield 'targ%d%d'%(t,k),f'-../char{t}0/enemy clear'+pos(x-2,y)+f' w2028a54={x*256+128:x} w2028a58={y*256+128:x} w2028a6c=1000 w2028a6e=1000 b2028a70=16 20'+mp+f' @pre 16:{k} @act 60 @mid 160:{k} 40'
 for i in [8,12,14,88,93,4]:
  yield 'wear%d'%i,load(0)+f' w20297a4={0x1800+i:x} b20297a6=2c 25'+inv+' @pre 15:1 45 @act 14:2 35 14:2 45'
if __name__=='__main__':many(targeted())
