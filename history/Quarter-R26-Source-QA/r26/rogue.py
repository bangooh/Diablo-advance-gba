from combat import *
def shoot(d):
 n='arrow26'+str(d)
 b=Path('tests/cls261/ew').read_bytes()
 x=w(b,0x25f98);y=w(b,0x25f94)
 b=run(n,state(1),'clear 25 '+enemy(b,0,15000,6)+f' w2028a54={x:x} w2028a64={x:x} w2028a58={y+d:x} w2028a68={y+d:x} 25 @pre 30:2 60 @t 150 @u 110:1 60')
 print(d,[(w(a,0x28a48),w(a,0x28a6c))for t in ['pre','t','u','ew']if(a:=Path('tests',n,t).read_bytes())])
pool(shoot,[180,260,400,512,700,900])
