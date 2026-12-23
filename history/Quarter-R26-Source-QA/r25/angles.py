from lab import *
def angle(t):
 seed,i=t
 p=root.parent/('seed'+str(seed))
 cmd='clear 20 clear down 10 '+''.join('w2028a4c=%x b20376f4=1 24 @a%d '%(a*32,a)for a in range(8))
 name='yaw%d_%d'%t
 run(name,p/f's{i}',cmd)
 b=(p/f'f{i}').read_bytes()
 for a in range(8):
  y=(Path('tests')/name/f'a{a}').read_bytes()
  assert y[0x29a98]==i-1 and y[0x20455:0x21d55]==b[0x20455:0x21d55],(seed,i,a)
 return 8
print(sum(pool(angle,[(s,i)for s in [0,7,17]for i in [5,6,7,8,13,14]])))
