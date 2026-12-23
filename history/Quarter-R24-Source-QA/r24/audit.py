from play import *
for i in range(1,16):
 b=(Path('tests/route0/f'+str(i)).read_bytes() if i<5 else ew('afterdeal') if i==5 else Path('tests/travel15/f'+str(i)).read_bytes())
 assert b[0x29a98]==i-1
assert ew('route0')[0x29a98]==3 and ew('trade')[0x2660b]==3
assert ew('wand')[0x297a4]==100 and ew('counsel')[0x297a4]==255 and ew('counsel')[0x26623]==2
assert ew('books')[0x26623]==6 and ew('slain')[0x26613]==3 and ew('hell')[0x29a98]==15
for i in range(4):
 assert Path(f'tests/seals/l{i}').read_bytes()[0x375d1:0x375f1:8]==bytes([16]*(i+1)+[0]*(3-i))
v=ew('victory');z=ew('resume')
assert v[0x26604:0x26624]==z[0x26604:0x26624] and z[0x26609]==3 and z[0x29a98]==15 and z[0x26619]==140
assert Path('end.sav').stat().st_size==131072
for i in (5,9,13):
 assert ew('home'+str(i))[0x25fac] and not ew('return'+str(i))[0x25fac]
 assert ew('return'+str(i))[0x29a98]+1==i and ew('shortcut'+str((i-1)//4))[0x29a98]+1==i
print('PASS assisted route, gates, portals, levers, victory and reload')
