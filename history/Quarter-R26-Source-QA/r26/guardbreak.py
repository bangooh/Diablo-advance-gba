from combat import *
item=run('bucklerbreak','tests/buy260_2/s',' 14:80 24 14:80 24 14:1 50 14:1 60 14:1 60')[0x297a0:0x297b0]
print(item.hex())
b=Path('tests/cls260/ew').read_bytes()
cmd='clear w2028a48=7000 '+enemy(b,0,20000,30)+' '.join(f'b{0x20297a0+i:x}={v:x}'for i,v in enumerate(item))+' b20297a6=2d b20297a5=1 b2037767=30 w203234c=1 w2028a50=40 '
cmd+=' '.join(f'90 @t{j}'for j in range(80))
a=run('guardbreak',state(0),cmd)
last=-1
for j in range(80):
 a=Path('tests/guardbreak','t'+str(j)).read_bytes()
 if last!=a[0x297a5]:last=a[0x297a5];print(j,last,hex(int.from_bytes(a[0x3aa20:0x3aa24],'little')),a[0x297a4])
