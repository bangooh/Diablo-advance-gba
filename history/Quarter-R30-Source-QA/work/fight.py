from use import *
def state(i):return 'tests/cls26%d/s.30'%i
def enemy(b,j=0,hp=1,k=6):
 x=w(b,0x25f98);y=w(b,0x25f94)
 a=0x2028a54+40*j
 return f' w{a:x}={x+180:x} w{a+4:x}={y:x} w{a+16:x}={x+180:x} w{a+20:x}={y:x} w{a+24:x}={hp:x} w{a+26:x}={hp:x} b{a+28:x}={k:x} b{a+29:x}=0 b{a+38:x}=0 '
def combat(i):
 n='fight30%d'%i
 b=(Path('tests')/('cls26%d'%i)/'ew').read_bytes()
 cmd='clear 20 @base '+''.join(enemy(b,j)+f' w2028a48=46 12 110:1 42 @k{j} ' for j in range(24))
 z=run(n,state(i),cmd,rom='r30.gba')
 print(i,'kills',w(z,0x3aa28),z[0x29710:0x29750].hex())
def skill(i):
 n='skill30%d'%i
 b=(Path('tests')/('cls26%d'%i)/'ew').read_bytes()
 z=run(n,state(i),'clear 20 '+(enemy(b,0,15000) if i==1 else '')+' w2039f80=0 @pre 15:2 30 @t 120 @u 210',rom='r30.gba')
 for y in ('pre','t','u','ew'):
  a=Path('tests',n,y).read_bytes()
  print(i,y,w(a,0x28a48),w(a,0x39f80),w(a,0x28a6c),a[0x25f70])
if __name__=='__main__':
 pool(skill,range(3));pool(combat,range(3))
