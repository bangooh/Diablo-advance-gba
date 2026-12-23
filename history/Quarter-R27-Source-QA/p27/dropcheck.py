from combat import *
def trial(t):
 k,v=t
 name='d%d_%d'%(k,v)
 a=Path('tests/cls260/ew').read_bytes()
 cmd='clear 20 1 '+''.join(enemy(a,j,1,k)+f' w2028a48=46 14 123:1 44 @k{j} 'for j in range(7))
 b=run(name,state(0),cmd,rom='r%d.gba'%v)
 print(k,v,b[0x376fc],[b[0x3a0f8+16*j:0x3a108+16*j].hex() for j in range(7)if b[0x3a0fc+16*j]!=255],b[0x39fb8:0x39fd8].hex())
pool(trial,[(k,v) for k in (6,108,181) for v in [26,27]])
