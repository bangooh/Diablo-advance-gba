from pathlib import Path
import subprocess as sp
def val(f,a):return int.from_bytes(Path(f).read_bytes()[a:a+4],'little')
def run(args):
 sp.run(['./sim','QR74.gba']+args.split(),stdout=sp.DEVNULL,stderr=sp.DEVNULL,check=True)
scene=Path('hit').read_text().split(' -rogue ')[1].split(' 40 @aim')[0]
for hero,args in [('en72','clear'),('rogue',scene)]:
 for maximum in [10,22,47,100]:
  cost=(maximum*64*3+5)//10
  run(f'-{hero} {args} b203a0b3=0 b203a0b4=0 40 w2037750={maximum:x} w2039f80={maximum*64:x} @pre 12:2 @post')
  debit=val('pre',0x39f80)-val('post',0x39f80)
  print(hero,maximum,cost,debit)
  assert debit==cost
run('-rogue '+scene+' 40 8:2 '+' '.join(f'3 @s{i}' for i in range(85)))
prev=11
for i in range(85):
 f=f's{i}'
 n=val(f,0x28a28)
 if n!=prev: print(i,n,val(f,0x28a18),val(f,0x39f80))
 prev=n
end=next(i for i in range(85) if val(f's{i}',0x28a28)==0)
assert val(f's{end}',0x28a18)==0
run('-rogue '+scene+f' 40 8:2 {3*(end+1)} @last 10:2 @next')
print('last arrow timer, remaining arrows, second volley, MP debit',val('last',0x28a18),val('last',0x28a28),val('next',0x28a28),val('last',0x39f80)-val('next',0x39f80))
assert not val('last',0x28a28) and val('next',0x28a28)>0 and val('last',0x39f80)-val('next',0x39f80)==422
run('-rogue clear 40 @pre 12:2 @post')
assert val('pre',0x39f80)==val('post',0x39f80)
print('PASS')
