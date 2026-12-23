from lab import *
sel=' 15:4 40'
inv=' 14:8 30 14:10 40'
a=' 15:1 45'
def trials():
 for t in range(3):
  args=load(1)+sel*t+' clear'+pos(55,59)+' w2028a54=3880 w2028a58=3b80 w2028a6c=1000 b2028a70=16 20 @pre'
  for k in (1,2,0):
   yield 'hit%d%d'%(t,k),args+f' 200:{k} 60'
  yield 'cls%d'%t,load(0)+sel*t+inv
 for t in range(3):
  yield 'eq%d'%t,load(0)+inv+' 14:40 35'*t+a+' 14:80 35'+a
if __name__=='__main__':many(trials())
