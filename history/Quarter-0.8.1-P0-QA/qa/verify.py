from pathlib import Path
import re,struct
def memory(case,a,n=4):return Path(case+'/ew').read_bytes()[a:a+n]
def value(case,a,n=4):return int.from_bytes(memory(case,a,n),'little')
def log(case):return Path(case+'/log').read_text()
def ok(group):print('PASS',group)
assert len(re.findall('tab1 npc0',log('repeat2')))==50 and ' m0 ' in log('repeat2').splitlines()[-2]
for case,gold in dict(g01=9975,g02=8960,sell2=9981,repair=9951,charge=9744,witch=9962,g61=9950,wirt=12532,full=10000,poor=0).items():
 assert value(case,0x29720)==gold,case
assert value('charge',0x29798,1)==40 and value('repair',0x29795,1)==24 and value('healer',0x28a48)==70
ok('shop balances, repair, recharge, heal, repeat navigation')
for src,dst in [('tsave','tsaveload'),('dsave','dsaveload'),('slotgear','gearreload')]:
 for a,n in [(0x29790,752),(0x29720,4),(0x26604,34),(0x28a48,4),(0x29a98,4),(0x25f94,8)]:
  assert memory(src,a,n)==memory(dst,a,n),(src,a)
ok('inventory, gear, quest state, visits, position, floor, health and gold after cold restart')
assert [value('corrupt'+str(i),0x29720) for i in range(3)]==[0x2222,0x1111,0]
assert value('corrupt2',0x25f70)==9
ok('newest bank, fallback to older bank, two damaged banks')
seq=re.findall(r'wait \d+\n\d+ f\d+ m0 t(\d) lv(\d+)',log('both2'))
assert seq==[('0',str(i)) for i in list(range(16))+list(range(14,-1,-1))]+[('1','0')]
assert value('kill',0x25fa8)==141
assert 'hp0 ' in log('death') and value('death',0x28a48)==70 and value('death',0x25fac)==1
ok('32 stair transitions, defeat overlay via injected damage, death and new game')
for i in range(4):
 assert value('shortcut%d'%i,0x29a98)==4*i and not value('shortcut%d'%i,0x25fac)
assert value('unlockload',0x29a98)==4 and value('cancel',0x25fac)==1
ok('entrance, cancel, shortcut unlock and persistence')
for i in range(5):
 s=log('test%d'%i)
 assert re.search(r'(68|72) f\d+ m0 t1',s) and re.search(r'81 f\d+ m0 t0',s)
assert value('closed',0x25f98)<0x1600<=value('through',0x25f98)
assert value('dooragain',0x3235c+2822//8,1)&64==0
assert value('wall',0x25f94)==0x2380
ok('five scroll round trips, sampled collision, door toggle')
assert Path('loops.log').read_text().count('loops 1')==6 and Path('loops.log').read_text().count('late 0')==6
assert 'block 484' in Path('voice.log').read_text()
ok('six music loops, complete wounded speech')
assert Path('hour.sav').stat().st_size==131072
assert value('hourload',0x29720)==0x310b
assert max(Path('hour.sav').read_bytes()[i+5] for i in [0,65536])==12
ok('216000 idle frames plus 12 menu saves and a cold restart')
