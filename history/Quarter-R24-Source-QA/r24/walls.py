from quest import *
def start(t):
 i,x,y,a=t
 for n,r in [('old','base.gba'),('wall','r24.gba')]:
  src='tests/natural13/s' if i==13 else i
  b=run(n+str(i),src,'clear 20 clear '+tp(x,y)+f'w2028a4c={a:x} b20376f4=1 5 50',rom=r)
  assert (Path('tests/travel15/f13').read_bytes() if i==13 else f(i))[0x20455:0x21d55]==b[0x20455:0x21d55]
run('natural13', 'tests/afterdeal/s',' clear down 24 18:1 90 ready 100 '*8+' +s')
pool(start,[(5,26,42,96),(13,46,62,128)])
scene(['old5','wall5','old13','wall13'],'compare',2)
