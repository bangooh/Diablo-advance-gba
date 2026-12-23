from discover import *
def w(b,p):return int.from_bytes(b[p:p+2],'little')
def act(t):
 i,j=t;n='use26%d_%d'%t
 b=run(n,'tests/magic26%d/s'%i,'14:80 22 '*j+' 14:1 55 14:2 60 18:2 80 w2039f80=1180 @pre 22:2 12 @mid 75')
 a=(Path('tests')/n/'pre').read_bytes()
 return [i,j,a[0x25f70],w(a,0x39f80),w(b,0x39f80),b[0x25f70]]
def buy(t):
 n='pay26%d_%d'%t
 b=run(n,'tests/buy26%d_%d/s'%t,'14:1 50 @a 14:1 60 @b 14:1 60')
 return [t,w(b,0x29720),b[0x29794:0x29a74:16].hex()[:16]]
if __name__=='__main__':
 group(pool(probe,range(4)),'all')
 for r in pool(act,[(i,j)for i in range(4) for j in range(6 if i==3 else 7)]):print(*r)
 for r in pool(buy,[(0,1),(0,2),(3,1),(5,1),(6,1)]):print(*r)
