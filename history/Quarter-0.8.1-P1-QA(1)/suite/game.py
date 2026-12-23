import lab
from checks import *
lab.rom=next(Path('.').glob('*P1.gba')).resolve()
def new(t,d=0):return start.replace('16:0 40',('16:80 40 '*t)+'16:0 40').replace('45 14:1 100','45 '+'16:80 40 '*d+'14:1 150')
def games():
 for t in range(3):
  for d in range(3):
   yield 'char%d%d'%(t,d),new(t,d)+' @town down 20 15:1 140 ready 70 @first clear'+pos(55,59)+' w2028a54=3880 w2028a58=3b80 w2028a6c=1000 b2028a70=16 20 +enemy @pre 180:1 40'
def items():
 for j in range(1,105):
  yield 'it%03d'%j,load(0)+f' w20297a4={j:x} 25'+inv+' @pre 15:100 55 14:1 45 @used 14:2 45 14:2 45'
if __name__=='__main__':
 many(games());many(items())
