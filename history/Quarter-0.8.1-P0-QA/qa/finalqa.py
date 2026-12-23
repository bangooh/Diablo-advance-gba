from long import *
from struct import pack_into
a=' 14:1 65';b=' 15:2 65';n=' 14:80 25'
shop=start+' w2029720=2710 '+loc(0)
# mGBA test only, once requested, call the game's monster damage routine
raw=bytearray(next(Path('.').glob('*P0.gba')).read_bytes())
hook=0x20a44
target=hook+8+(int.from_bytes(raw[hook:hook+4],'little')&0xffffff)*4
p=0x1ffec00
code=[0xe92d401f,0xe59f4024,0xe5940000,0xe3500000,0x0a000004,0xe3a01000,0xe5841000,0xe3a01c7f,0xe59fc00c,0xe1a0e00f,0xe12fff1c,0xe8bd401f,0xea000000|(((target-p-56)//4)&0xffffff),0x203fea0,0x8040e10]
code[1]=0xe59f4028
code[4]=0x0a000005
code[8]=0xe59fc010
assert not any(raw[p:p+60])
pack_into('<15I',raw,p,*code)
pack_into('<I',raw,hook,0xeb000000|((p-hook-8)//4))
Path('injected.gba').write_bytes(raw)
def jobs():
 yield 'kill',start+(flags+d)*16+' w20291ec=1 w203fea0=30 50 840 14:8 70',[-4,-3,-1],None,Path('injected.gba')
 yield 'sell2',shop+n+a*3+b*2+n*3+a*3+b*3,[-11,-9,-7,-1]
 yield 'repeat2',shop+(n+a+b)*25+b,[-5,-1]
 yield 'adria',start+' w2029720=2710 '+loc(3)+n+a*3+b*2+n*2+a*3+b*4,[-13,-11,-9,-1]
 yield 'tp2',start+d+portal,[37,-1]
 yield 'credits',start+(flags+d)*16+' clear 50 w2025fa8=1 840 14:8 40',[-3,-1]
 yield 'both2',start+(flags+d)*16+(flags+u)*16,[-1]
 yield 'slot',start+' w2029720=1111 40'+save+' w2029720=2222 40'+a+' 210',[-1],'slot2.sav'
def trial2(t):run(*t)
with ThreadPoolExecutor(5) as pool:list(pool.map(trial2,jobs()))
for i in range(3):
 raw=bytearray(Path('slot2.sav').read_bytes())
 if i:raw[65536+20]^=1
 if i==2:raw[20]^=1
 s='corrupt%d'%i
 Path(s+'.sav').write_bytes(raw)
 run(s,load,[6,8,10],s+'.sav')
