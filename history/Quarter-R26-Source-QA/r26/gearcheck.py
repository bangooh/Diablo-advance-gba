from combat import *
def gear(slot):
 n='slot26_'+str(slot)
 # Force a single worn item in a controlled combat, slot metadata only.
 a=Path('tests/cls260/ew').read_bytes()
 cmd='clear w2028a48=7000 '+enemy(a,0,30000,30)+f' b2029796={40+slot:x} b2029795=2 b2037767={1<<slot:x} '
 cmd+=' '.join((' 65:1 ' if slot==4 else ' 65 ')+f'@t{j}' for j in range(50))
 b=run(n,state(0),cmd)
 last=-1
 for j in range(50):
  b=Path('tests',n,'t'+str(j)).read_bytes()
  if last!=b[0x29795]:
   last=b[0x29795];print(slot,j,last,hex(int.from_bytes(b[0x3aa20:0x3aa24],'little')),b[0x29794],flush=True)
pool(gear,[0,4,5,6])
