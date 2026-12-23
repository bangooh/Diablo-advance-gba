from menu import *
def probe(k):
 n='magic26'+str(k);run(n,5,'clear '+''.join(f'b{0x203a0d0+i:x}=1 'for i in range(37))+' w2039f80=7000 40 14:8 25 14:100 40 '+'14:10 22 '*k+' 30 +s')
 return n
def shop(t):
 i,j=t;n='buy26%d_%d'%t
 b=run(n,'tests/npc26%d/s'%i,'14:80 25 '*j+' 14:1 55 @menu +s')
 return n
if __name__=='__main__':
 group(pool(probe,range(6)),'pages')
 group(pool(shop,[(0,1),(0,2),(0,3),(0,4),(3,1),(3,2),(3,3),(5,1),(6,1),(7,1)]),'shop2')
