from story import *
def gate(i):
 b=step('shortcut'+str(i),state('counsel'),' 15:2 50 '*7+' down '+a+' 14:80 30 '*i+a+'ready 120')
 assert not b[0x25fac] and b[0x29a98]==4*i
pool(gate,[1,2,3])
b=step('locked',None,Path('r32/start').read_text()+' 110 down '+a+' 14:80 30 '+a)
assert b[0x25fac]
scene(['locked','shortcut1','shortcut2','shortcut3'])
