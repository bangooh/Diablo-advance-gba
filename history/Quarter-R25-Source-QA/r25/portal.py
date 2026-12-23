from play import *
assign=' 14:8 25 14:100 40 14:10 24 '+' 14:80 30 '*4+' 14:1 50 14:2 60 18:2 80 '
def cast(i):
 b=run('portal'+str(i),i,'clear '+reset+' 45 14:4 20 14:4 55 b203a0d7=1 '+assign+'  w2039f80=1180 22:2 55 60 +s')
 print(i,b[0x25fac],b[0x39f7c],b[0x26624:0x26644].hex())
if __name__=='__main__':
 pool(cast,[5,9,13]);scene(['portal5/'+str(j)for j in [13,19,21,23]]+['portal5','portal9','portal13'])
def travel(i):
 n='portal'+str(i);b=ew(n)
 print(i,b[0x25f94:0x25f9c].hex(),b[0x26634:0x2663a].hex())
 b=run('home'+str(i),state(n),tp(b[0x26635],b[0x26637])+a+'ready 150 +s')
 print('home',i,b[0x25fac],b[0x25f94:0x25f9c].hex(),b[0x26634:0x2663a].hex())
if __name__=='__main__':pool(travel,[5,9,13])
def returntrip(i):
 b=run('return'+str(i),state('home'+str(i)),tp(49,47)+a+'ready 130 +s')
 print('return',i,b[0x25fac],b[0x29a98]+1,b[0x25f94:0x25f9c].hex())
 assert b[0x25fac]==0 and b[0x29a98]+1==i
if __name__=='__main__':pool(returntrip,[5,9,13])
