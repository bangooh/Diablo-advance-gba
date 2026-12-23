from pathlib import Path
import subprocess as sp
def run(args):
 sp.run(['./sim','QR74.gba']+args.split(),stdout=sp.DEVNULL,stderr=sp.DEVNULL,check=True,timeout=8)
def u(f,a,n=4):return int.from_bytes(Path(f).read_bytes()[a:a+n],'little')
def gold(x,k=1,cap=False,wall=False):
 q='w2029720=93f6 w2029722=7735' if cap else ''
 if wall:q+=' b%x=0'%(0x2020455+80*46+x)
 run(f'-prop clear b20375c0=0 w2025f98=b80 w2032342=b w2032340=8000 w2039fb0={x:x}80 w2039fb2=2e80 w2039fb4=2a w2039fb6=c{k:02x} w203a0c0=1 {q} 24 @p 10:10 @m 35 @e')
 return [u(f,0x29720) for f in 'pme']+[u('e',0x39fb4,2),u('e',0x3a0c0)]
print('Gold / standing, walking, delayed, value left, count')
for a in [(11,),(12,),(12,1,False,True),(11,1,True),(11,2)]:print(a,gold(*a))
test=Path('hit').read_text().split(' -rogue ')[1].split(' 40 @aim')[0]
for cls,args,cost in [('en72','clear',192),('rogue',test,422)]:
 for mana in [cost-1,cost,640]:
  run(f'-{cls} {args} b203a0b3=0 b203a0b4=0 40 w2039f80={mana:x} @pre 12:2 @post')
  delta=u('pre',0x39f80)-u('post',0x39f80)
  hp=u('pre',0x28a48)-u('post',0x28a48)
  print(cls,mana,'delta(Q6)',delta,'HP',hp)
  assert hp==0 and delta==(cost if mana>=cost else 0)
for i in range(1,13):assert u('map%d'%i,0x29a98)==i-1
assert u('map6',0x375ce,1)==8
assert u('shift',0x28a58)==u('again',0x28a58)==0x768
for f,row,col in [('ring',4,1),('hand',4,4),('belt',5,0),('back',3,0)]:
 assert (u(f,0x289cc),u(f,0x289d0))==(row,col)
assert u('closed',0x25f70)==0
print('PASS')
