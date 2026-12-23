from views import *
def probe(j):
 n='trybone'+str(j)
 intro=['',' 40 16:1 90 ',' 40 16:1 90 16:2 90 ',' 40 16:1 90 16:1 90 ',' 40 16:1 90 16:2 90 16:2 70 ',' 40 16:1 90 16:1 90 16:1 90 '][j%6]
 cmd='clear '+tp(8,8)+intro+' 50 @snap '+(' b203ab14=12 down 'if j<6 else tp(30,69))+' 30 16:1 90 ready 420 +s'
 b=run(n,6,cmd,'r28.gba')
 a=Path('tests/'+n+'/snap').read_bytes()
 print(j,a[0x25f70],a[0x26604:0x26614].hex(),b[0x29a98]+1,b[0x25f70])
 if b[0x29a98]==17:capture('ossuary'+str(j),'tests/'+n+'/s','clear up ','r28.gba')
pool(probe,range(12))
