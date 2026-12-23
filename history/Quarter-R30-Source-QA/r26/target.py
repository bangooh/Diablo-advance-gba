from use import *
def test(t):
 i,j=t;n='tgt26%d_%d'%t
 b=run(n,'tests/magic26%d/s'%i,'14:80 22 '*j+' 14:1 55 14:2 60 18:2 80 w2039f80=4000 w2028a54=f80 w2028a58=3d80 w2028a64=f80 w2028a68=3d80 w2028a6c=2000 w2028a6e=2000 b2028a70=1e 10 @pre 22:2 15 @mid 80')
 a=(Path('tests')/n/'pre').read_bytes()
 return [i,j,(w(a,0x39f80)-w(b,0x39f80))/64,(w(a,0x28a6c)-w(b,0x28a6c))/64,b[0x25f70]]
def cls(i):
 n='cls26'+str(i)
 s=Path('r32/start').read_text().replace('16:0','16:80 25 '*i or '16:0')
 b=run(n,None,s+' 120 clear down 24 16:1 85 ready 130 +s 16:8 30 14:100 45')
 return n
if __name__=='__main__':
 group(pool(cls,range(3)),'classes')
 for r in pool(test,[(i,j)for i in range(4) for j in range(6 if i==3 else 7)]):print(*r)
