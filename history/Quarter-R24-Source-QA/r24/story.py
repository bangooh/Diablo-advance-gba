from portal import *
from more import kill
def step(n,s,c):
 b=run(n,s,c+' +s')
 print(n,b[0x25fac],b[0x29a98]+1,b[0x26604:0x26624].hex(),b[0x297a4],b[0x25f94:0x25f9c].hex(),b[0x26634:0x2663a].hex(),[k for k in enemies(b)if 96<=k[-1]<=100])
 return b
if __name__=='__main__':
 b=step('wand',state('travel15'),'clear '+act(24,40)+a+' b203a0d7=1 '+assign+' w2039f80=1180 22:2 100')
 b=step('counsel',state('wand'),tp(b[0x26635],b[0x26637])+a+'ready 140 '+act(54,16))
 b=step('red',state('counsel'),' 15:2 50 '*7+act(49,47)+'ready 120 clear '+act(57,13)+'ready 120')
 b=step('books',state('red'),isolate(36)+''.join(act(x,y) for x,y in [(10,29),(11,13),(29,30),(27,13),(19,20),(19,30)]))
 _,x,y,_=next(e for e in enemies(b)if e[3]==100)
 b=step('slain',state('books'),kill(36,x,y))
 b=step('hell',state('slain'),act(19,16)+'ready 90 clear down '+a+' ready 100')
 b=step('seals',state('hell'),isolate(48)+''.join(act(x-1,y)+' @l%d '%n for n,x,y,k,t in props(b)))
 b=step('victory',state('seals'),tp(18,63)+' boss 60:1 25 '*1+' 100:1 25 '*5+' 450')
