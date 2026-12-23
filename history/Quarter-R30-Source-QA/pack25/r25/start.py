from lab import *
def start(t):
 i,x,y,a=t
 b=run('wall'+str(i),i,'clear 20 clear '+tp(x,y)+f'w2028a4c={a:x} b20376f4=1 5 50')
 assert f(i)[0x20455:0x21d55]==b[0x20455:0x21d55]
def go():
 b=run('end',16,' b2026609=2 b2026623=7 b2026613=3 '+' '.join(tp(x-1,y)+' 35 15:1 60 @l%d'%n for n,x,y,k,t in props(f(16)))+' boss 20 boss 150:1 500 +s')
 print(b[0x26604:0x26630].hex())
pool(start,[(5,26,42,96),(13,48,63,128)])
go()
